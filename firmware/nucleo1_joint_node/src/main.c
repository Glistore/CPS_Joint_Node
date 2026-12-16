/*
 * CPS Joint Node — Bench DUT Firmware (Nucleo #1, NUCLEO-H723ZG, Zephyr RTOS)
 *
 * Implements the 4-task Rate-Monotonic architecture + Fig. 4 SAFE-STOP FSM:
 *   - T1 (prio 1, 1 kHz / 1 ms): Driver exchange via FDCAN1 (CAN FD loopback)
 *   - T2 (prio 2, 500 Hz / 2 ms): Sensor acquisition via SPI1 (PB5<->PA6 loopback) + ADC1 (PA3)
 *   - T3 (prio 3, 200 Hz / 5 ms): Impedance control (Eq. 1) + FSM (Fig. 4, Eq. 4) + M1_OUT (PD14)
 *   - T4 (prio 4, 100 Hz / 10 ms): Redundant backbone Ch A/B via FDCAN2/FDCAN3 (CAN FD loopback)
 *
 * Interactive bench commands via ST-LINK VCP (USART3 @ 115200 baud) or USER button (PC13):
 *   '0' : IDLE mode (1 frame/ch on backbone, normal operation)
 *   '1' : LOADED mode (8x 64B CAN FD burst/cycle on backbone + synthetic bus load)
 *   '2' : Inject single-channel loss (Ch A timeout -> DEGRADED)
 *   '3' : Inject dual-channel loss with sigma=1 (SAFE-STOP 500 ms ramp -> FAULT)
 *   '4' : Inject dual-channel loss with sigma=0 (SAFE-STOP immediate cut -> FAULT)
 *   's' : Toggle ACTIVE <-> STANDBY start command
 *   'r' : Clear injected faults, reset FSM to STANDBY->ACTIVE, and zero WCET stats
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/can.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/printk.h>

#include <cmsis_core.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "state_machine.h"

#define CPU_FREQ_HZ             550000000.0f
#define US_PER_CYCLE            (1000000.0f / CPU_FREQ_HZ)

#define T1_PERIOD_MS            1U
#define T2_PERIOD_MS            2U
#define T3_PERIOD_MS            5U
#define T4_PERIOD_MS            10U

#define RM_STACK_SIZE           2048
#define T1_PRIO                 1
#define T2_PRIO                 2
#define T3_PRIO                 3
#define T4_PRIO                 4

#define SPI_FRAME_LEN           16U
#define ADC_CH_VBUS             15U
#define ADC_ACQ_TICKS_811       811U /* Max STM32H7 sampling time (~23.6 us @ 34.375 MHz) */

#define BENCH_FLAG_LOADED       BIT(0)
#define BENCH_FLAG_FAULT_CHA    BIT(1)
#define BENCH_FLAG_FAULT_CHB    BIT(2)
#define BENCH_FLAG_SIGMA_LOAD   BIT(3)
#define BENCH_FLAG_START        BIT(4)

/* Devicetree devices & GPIOs */
static const struct gpio_dt_spec m1_out_gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(m1_out), gpios);
static const struct gpio_dt_spec dbg_degraded_gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(dbg_degraded), gpios);
static const struct gpio_dt_spec dbg_safestop_gpio = GPIO_DT_SPEC_GET(DT_NODELABEL(dbg_safestop), gpios);

static const struct gpio_dt_spec led_green = GPIO_DT_SPEC_GET(DT_ALIAS(led0), gpios);
static const struct gpio_dt_spec led_yellow = GPIO_DT_SPEC_GET(DT_ALIAS(led1), gpios);
static const struct gpio_dt_spec led_red = GPIO_DT_SPEC_GET(DT_ALIAS(led2), gpios);
static const struct gpio_dt_spec user_btn = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);

static const struct device *const spi1_dev = DEVICE_DT_GET(DT_NODELABEL(spi1));
static const struct device *const adc1_dev = DEVICE_DT_GET(DT_NODELABEL(adc1));
static const struct device *const fdcan1_dev = DEVICE_DT_GET(DT_NODELABEL(fdcan1));
static const struct device *const fdcan2_dev = DEVICE_DT_GET(DT_NODELABEL(fdcan2));
static const struct device *const fdcan3_dev = DEVICE_DT_GET(DT_NODELABEL(fdcan3));
static const struct device *const console_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));

CAN_MSGQ_DEFINE(fdcan1_rx_msgq, 16);
CAN_MSGQ_DEFINE(fdcan2_rx_msgq, 32);
CAN_MSGQ_DEFINE(fdcan3_rx_msgq, 32);

/* Shared execution & bench statistics */
typedef struct {
	uint32_t max_cycles;
	uint64_t sum_cycles;
	uint32_t exec_count;
	uint32_t deadline_misses;
} rm_stats_t;

typedef struct {
	const struct device *dev;
	struct k_msgq *msgq;
	uint32_t tx_ok;
	uint32_t rx_ok;
	uint32_t err_count;
} can_chan_ctx_t;

static struct {
	rm_stats_t rm[4];
	uint32_t spi_ok;
	uint32_t spi_err;
	uint16_t adc_last_raw;
	float vbus_est_v;
	can_chan_ctx_t can1;
	can_chan_ctx_t can2;
	can_chan_ctx_t can3;
	cps_fsm_ctx_t fsm;
	uint32_t bench_flags;
	bool can_ready;
	bool spi_ready;
	bool adc_ready;
} g_ctx = {
	.can1 = { .dev = fdcan1_dev, .msgq = &fdcan1_rx_msgq },
	.can2 = { .dev = fdcan2_dev, .msgq = &fdcan2_rx_msgq },
	.can3 = { .dev = fdcan3_dev, .msgq = &fdcan3_rx_msgq },
	.bench_flags = BENCH_FLAG_START | BENCH_FLAG_SIGMA_LOAD,
};

/* Per-task synchronization objects */
static K_SEM_DEFINE(t1_sem, 0, 1);
static K_SEM_DEFINE(t2_sem, 0, 1);
static K_SEM_DEFINE(t3_sem, 0, 1);
static K_SEM_DEFINE(t4_sem, 0, 1);

static void dwt_cyccnt_enable(void)
{
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0U;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

static void record_rm_sample(uint8_t idx, uint32_t cycles)
{
	unsigned int key = irq_lock();
	rm_stats_t *st = &g_ctx.rm[idx];

	if (cycles > st->max_cycles) {
		st->max_cycles = cycles;
	}
	st->sum_cycles += cycles;
	st->exec_count++;
	irq_unlock(key);
}

static void rm_timer_release(uint8_t idx, struct k_sem *sem)
{
	if (k_sem_count_get(sem) > 0U) {
		g_ctx.rm[idx].deadline_misses++;
	} else {
		k_sem_give(sem);
	}
}

static void t1_timer_cb(struct k_timer *t) { ARG_UNUSED(t); rm_timer_release(0U, &t1_sem); }
static void t2_timer_cb(struct k_timer *t) { ARG_UNUSED(t); rm_timer_release(1U, &t2_sem); }
static void t3_timer_cb(struct k_timer *t) { ARG_UNUSED(t); rm_timer_release(2U, &t3_sem); }
static void t4_timer_cb(struct k_timer *t) { ARG_UNUSED(t); rm_timer_release(3U, &t4_sem); }

static K_TIMER_DEFINE(t1_timer, t1_timer_cb, NULL);
static K_TIMER_DEFINE(t2_timer, t2_timer_cb, NULL);
static K_TIMER_DEFINE(t3_timer, t3_timer_cb, NULL);
static K_TIMER_DEFINE(t4_timer, t4_timer_cb, NULL);

static int configure_fdcan_loopback(can_chan_ctx_t *ch, const char *name)
{
	const struct can_filter accept_all_std = {
		.id = 0U,
		.mask = 0U,
		.flags = 0U,
	};
	int rc;

	if (!device_is_ready(ch->dev)) {
		printk("[INIT] %s device not ready\n", name);
		return -ENODEV;
	}

	rc = can_set_mode(ch->dev, CAN_MODE_LOOPBACK | CAN_MODE_FD);
	if (rc != 0) {
		printk("[INIT] %s can_set_mode err=%d\n", name, rc);
		return rc;
	}

	rc = can_set_bitrate(ch->dev, 1000000U);
	if (rc != 0) {
		printk("[INIT] %s bitrate err=%d\n", name, rc);
		return rc;
	}

	rc = can_set_bitrate_data(ch->dev, 5000000U);
	if (rc != 0) {
		rc = can_set_bitrate_data(ch->dev, 4000000U);
	}
	if (rc != 0) {
		printk("[INIT] %s data bitrate err=%d\n", name, rc);
		return rc;
	}

	rc = can_add_rx_filter_msgq(ch->dev, ch->msgq, &accept_all_std);
	if (rc < 0) {
		printk("[INIT] %s filter err=%d\n", name, rc);
		return rc;
	}

	rc = can_start(ch->dev);
	if (rc != 0) {
		printk("[INIT] %s start err=%d\n", name, rc);
		return rc;
	}

	return 0;
}

static void can_loopback_burst(can_chan_ctx_t *ch, uint32_t std_id, uint8_t payload_bytes,
				   uint8_t burst_count, uint32_t seq)
{
	struct can_frame tx = {
		.id = std_id,
		.dlc = can_bytes_to_dlc(payload_bytes),
		.flags = CAN_FRAME_FDF | CAN_FRAME_BRS,
	};
	struct can_frame rx;

	for (uint8_t i = 0U; i < payload_bytes; i++) {
		tx.data[i] = (uint8_t)((seq + i) & 0xFFU);
	}

	for (uint8_t b = 0U; b < burst_count; b++) {
		tx.data[0] = b;
		if (can_send(ch->dev, &tx, K_NO_WAIT, NULL, NULL) == 0) {
			ch->tx_ok++;
		} else {
			ch->err_count++;
		}
	}

	while (k_msgq_get(ch->msgq, &rx, K_NO_WAIT) == 0) {
		ch->rx_ok++;
	}
}

static int init_peripherals(void)
{
	static const struct gpio_dt_spec *const out_pins[] = {
		&m1_out_gpio, &dbg_degraded_gpio, &dbg_safestop_gpio,
		&led_green, &led_yellow, &led_red,
	};

	for (size_t i = 0U; i < ARRAY_SIZE(out_pins); i++) {
		if (!gpio_is_ready_dt(out_pins[i])) {
			printk("[INIT] GPIO idx %u not ready\n", (unsigned int)i);
			return -ENODEV;
		}
		if (gpio_pin_configure_dt(out_pins[i], GPIO_OUTPUT_INACTIVE) != 0) {
			printk("[INIT] GPIO cfg fail idx %u\n", (unsigned int)i);
			return -EIO;
		}
	}

	if (gpio_is_ready_dt(&user_btn)) {
		(void)gpio_pin_configure_dt(&user_btn, GPIO_INPUT);
	}

	g_ctx.spi_ready = device_is_ready(spi1_dev);
	if (!g_ctx.spi_ready) {
		printk("[INIT] SPI1 not ready\n");
	}

	if (device_is_ready(adc1_dev)) {
		const struct adc_channel_cfg ch_cfg = {
			.gain = ADC_GAIN_1,
			.reference = ADC_REF_INTERNAL,
			.acquisition_time = ADC_ACQ_TIME(ADC_ACQ_TIME_TICKS, ADC_ACQ_TICKS_811),
			.channel_id = ADC_CH_VBUS,
			.differential = 0U,
		};
		if (adc_channel_setup(adc1_dev, &ch_cfg) == 0) {
			g_ctx.adc_ready = true;
		} else {
			printk("[INIT] ADC1 channel_setup failed\n");
		}
	} else {
		printk("[INIT] ADC1 not ready\n");
	}

	bool c1 = (configure_fdcan_loopback(&g_ctx.can1, "FDCAN1") == 0);
	bool c2 = (configure_fdcan_loopback(&g_ctx.can2, "FDCAN2") == 0);
	bool c3 = (configure_fdcan_loopback(&g_ctx.can3, "FDCAN3") == 0);
	g_ctx.can_ready = (c1 && c2 && c3);

	return 0;
}

/* Task 1 (Prio 1, 1 kHz): Local QDD Driver Exchange (FDCAN1 Loopback) */
static void t1_driver_exch_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
	uint32_t seq = 0U;

	while (true) {
		k_sem_take(&t1_sem, K_FOREVER);
		const uint32_t t0 = DWT->CYCCNT;

		if (g_ctx.can_ready) {
			can_loopback_burst(&g_ctx.can1, 0x101U, 16U, 1U, seq++);
		}

		record_rm_sample(0U, DWT->CYCCNT - t0);
	}
}

/* Task 2 (Prio 2, 500 Hz): IMU/Load-Cell SPI1 Loopback + V_bus ADC1 */
static void t2_sensor_acq_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);

	static const struct spi_config spi_cfg = {
		.frequency = 10000000U,
		.operation = SPI_OP_MODE_CONTROLLER | SPI_WORD_SET(8U) | SPI_TRANSFER_MSB,
		.slave = 0U,
	};
	uint8_t tx_buf_data[SPI_FRAME_LEN];
	uint8_t rx_buf_data[SPI_FRAME_LEN];
	int16_t adc_sample = 0;
	uint32_t seq = 0U;

	while (true) {
		k_sem_take(&t2_sem, K_FOREVER);
		const uint32_t t0 = DWT->CYCCNT;

		if (g_ctx.spi_ready) {
			for (uint8_t i = 0U; i < SPI_FRAME_LEN; i++) {
				tx_buf_data[i] = (uint8_t)((seq + i) & 0xFFU);
			}
			const struct spi_buf tx_b = { .buf = tx_buf_data, .len = SPI_FRAME_LEN };
			const struct spi_buf rx_b = { .buf = rx_buf_data, .len = SPI_FRAME_LEN };
			const struct spi_buf_set tx_s = { .buffers = &tx_b, .count = 1U };
			const struct spi_buf_set rx_s = { .buffers = &rx_b, .count = 1U };

			if (spi_transceive(spi1_dev, &spi_cfg, &tx_s, &rx_s) == 0 &&
			    memcmp(tx_buf_data, rx_buf_data, SPI_FRAME_LEN) == 0) {
				g_ctx.spi_ok++;
			} else {
				g_ctx.spi_err++;
			}
		}

		if (g_ctx.adc_ready) {
			const struct adc_sequence adc_seq = {
				.channels = BIT(ADC_CH_VBUS),
				.buffer = &adc_sample,
				.buffer_size = sizeof(adc_sample),
				.resolution = 16U,
			};
			if (adc_read(adc1_dev, &adc_seq) == 0) {
				g_ctx.adc_last_raw = (uint16_t)adc_sample;
				/* 3.3 V reference, 16-bit full scale, scaled for 24 V divider placeholder */
				g_ctx.vbus_est_v = ((float)g_ctx.adc_last_raw / 65535.0f) * 3.3f * 11.0f;
			}
		}

		seq++;
		record_rm_sample(1U, DWT->CYCCNT - t0);
	}
}

/* Task 3 (Prio 3, 200 Hz): Impedance Control (Eq. 1) + FSM (Fig. 4) + M1_OUT Toggle */
static void t3_imp_control_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
	float phase = 0.0f;
	const float dt_s = 0.005f;

	while (true) {
		k_sem_take(&t3_sem, K_FOREVER);

		/* FIRST operation on wakeup: toggle PD14/D10 for hardware TIM2 jitter logger */
		(void)gpio_pin_toggle_dt(&m1_out_gpio);
		const uint32_t t0 = DWT->CYCCNT;

		phase += 2.0f * 3.14159265f * 1.0f * dt_s;
		if (phase > 6.2831853f) {
			phase -= 6.2831853f;
		}

		const cps_imp_inputs_t imp = {
			.q_rad = 0.35f * sinf(phase),
			.dq_rad_s = 2.20f * cosf(phase),
			.q_ref_rad = 0.40f * sinf(phase),
			.dq_ref_rad_s = 2.50f * cosf(phase),
			.kp_nm_rad = 45.0f,
			.kd_nms_rad = 2.5f,
			.tau_ff_nm = 1.8f,
		};

		const uint32_t flags = g_ctx.bench_flags;
		const cps_fsm_inputs_t fsm_in = {
			.start_cmd = (flags & BENCH_FLAG_START) != 0U,
			.fault_ch_a = (flags & BENCH_FLAG_FAULT_CHA) != 0U,
			.fault_ch_b = (flags & BENCH_FLAG_FAULT_CHB) != 0U,
			.fault_drv = false,
			.fault_sensor = false,
			.fault_uv_ov = false,
			.loaded_sigma = (flags & BENCH_FLAG_SIGMA_LOAD) != 0U,
			.reset_cmd = false,
		};

		(void)cps_fsm_step_200hz(&g_ctx.fsm, &fsm_in, &imp);

		const bool is_degr = (g_ctx.fsm.state == CPS_STATE_DEGRADED);
		const bool is_safe_or_fault = (g_ctx.fsm.state == CPS_STATE_SAFE_STOP ||
					       g_ctx.fsm.state == CPS_STATE_FAULT);
		const bool is_active = (g_ctx.fsm.state == CPS_STATE_ACTIVE);

		(void)gpio_pin_set_dt(&dbg_degraded_gpio, is_degr ? 1 : 0);
		(void)gpio_pin_set_dt(&dbg_safestop_gpio, is_safe_or_fault ? 1 : 0);
		(void)gpio_pin_set_dt(&led_green, is_active ? 1 : 0);
		(void)gpio_pin_set_dt(&led_yellow, is_degr ? 1 : 0);
		(void)gpio_pin_set_dt(&led_red, is_safe_or_fault ? 1 : 0);

		record_rm_sample(2U, DWT->CYCCNT - t0);
	}
}

/* Task 4 (Prio 4, 100 Hz): Redundant Backbone Ch A (FDCAN2) & Ch B (FDCAN3) */
static void t4_backbone_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
	uint32_t seq = 0U;

	while (true) {
		k_sem_take(&t4_sem, K_FOREVER);
		const uint32_t t0 = DWT->CYCCNT;

		const bool loaded = (g_ctx.bench_flags & BENCH_FLAG_LOADED) != 0U;
		const uint8_t burst = loaded ? 8U : 1U;
		const uint8_t dlen = loaded ? 64U : 32U;

		if (g_ctx.can_ready) {
			if ((g_ctx.bench_flags & BENCH_FLAG_FAULT_CHA) == 0U) {
				can_loopback_burst(&g_ctx.can2, 0x201U, dlen, burst, seq);
			}
			if ((g_ctx.bench_flags & BENCH_FLAG_FAULT_CHB) == 0U) {
				can_loopback_burst(&g_ctx.can3, 0x202U, dlen, burst, seq);
			}
		}

		/* Synthetic FPU matrix/telemetry load when LOADED mode is active */
		if (loaded) {
			volatile float acc = 0.0f;
			for (int k = 0; k < 120; k++) {
				acc += sinf((float)k * 0.05f) * cosf((float)k * 0.03f);
			}
			ARG_UNUSED(acc);
		}

		seq++;
		record_rm_sample(3U, DWT->CYCCNT - t0);
	}
}

K_THREAD_DEFINE(t1_tid, RM_STACK_SIZE, t1_driver_exch_entry, NULL, NULL, NULL, T1_PRIO, 0, 0);
K_THREAD_DEFINE(t2_tid, RM_STACK_SIZE, t2_sensor_acq_entry,  NULL, NULL, NULL, T2_PRIO, 0, 0);
K_THREAD_DEFINE(t3_tid, RM_STACK_SIZE, t3_imp_control_entry, NULL, NULL, NULL, T3_PRIO, 0, 0);
K_THREAD_DEFINE(t4_tid, RM_STACK_SIZE, t4_backbone_entry,    NULL, NULL, NULL, T4_PRIO, 0, 0);

static void reset_stats_and_fsm(void)
{
	unsigned int key = irq_lock();

	for (int i = 0; i < 4; i++) {
		g_ctx.rm[i].max_cycles = 0U;
		g_ctx.rm[i].sum_cycles = 0U;
		g_ctx.rm[i].exec_count = 0U;
		g_ctx.rm[i].deadline_misses = 0U;
	}
	g_ctx.spi_ok = 0U;
	g_ctx.spi_err = 0U;
	g_ctx.can1.tx_ok = g_ctx.can1.rx_ok = g_ctx.can1.err_count = 0U;
	g_ctx.can2.tx_ok = g_ctx.can2.rx_ok = g_ctx.can2.err_count = 0U;
	g_ctx.can3.tx_ok = g_ctx.can3.rx_ok = g_ctx.can3.err_count = 0U;
	g_ctx.bench_flags &= ~(BENCH_FLAG_FAULT_CHA | BENCH_FLAG_FAULT_CHB);
	g_ctx.bench_flags |= (BENCH_FLAG_START | BENCH_FLAG_SIGMA_LOAD);
	cps_fsm_init(&g_ctx.fsm);
	irq_unlock(key);
}

static void handle_console_commands(void)
{
	unsigned char ch;

	if (!device_is_ready(console_dev)) {
		return;
	}

	while (uart_poll_in(console_dev, &ch) == 0) {
		switch (ch) {
		case '0':
			g_ctx.bench_flags &= ~BENCH_FLAG_LOADED;
			printk("[CMD] Mode -> IDLE\n");
			break;
		case '1':
			g_ctx.bench_flags |= BENCH_FLAG_LOADED;
			printk("[CMD] Mode -> LOADED\n");
			break;
		case '2':
			g_ctx.bench_flags |= BENCH_FLAG_FAULT_CHA;
			g_ctx.bench_flags &= ~BENCH_FLAG_FAULT_CHB;
			printk("[CMD] Fault M5 -> Ch A lost (expect DEGRADED)\n");
			break;
		case '3':
			g_ctx.bench_flags |= (BENCH_FLAG_FAULT_CHA | BENCH_FLAG_FAULT_CHB | BENCH_FLAG_SIGMA_LOAD);
			printk("[CMD] Fault M6 -> Ch A+B lost, sigma=1 (expect SAFE-STOP 500ms -> FAULT)\n");
			break;
		case '4':
			g_ctx.bench_flags |= (BENCH_FLAG_FAULT_CHA | BENCH_FLAG_FAULT_CHB);
			g_ctx.bench_flags &= ~BENCH_FLAG_SIGMA_LOAD;
			printk("[CMD] Fault -> Ch A+B lost, sigma=0 (expect immediate zero -> FAULT)\n");
			break;
		case 's':
		case 'S':
			g_ctx.bench_flags ^= BENCH_FLAG_START;
			printk("[CMD] Toggle START -> %s\n",
			       (g_ctx.bench_flags & BENCH_FLAG_START) ? "ON" : "OFF");
			break;
		case 'r':
		case 'R':
			reset_stats_and_fsm();
			printk("[CMD] Reset faults, FSM, and WCET stats\n");
			break;
		default:
			break;
		}
	}
}

static void print_telemetry_1hz(void)
{
	rm_stats_t snap[4];
	const float periods_us[4] = { 1000.0f, 2000.0f, 5000.0f, 10000.0f };
	float avg_us[4];
	float max_us[4];
	float u_avg_pct = 0.0f;
	float u_wcet_pct = 0.0f;

	unsigned int key = irq_lock();
	memcpy(snap, g_ctx.rm, sizeof(snap));
	irq_unlock(key);

	for (int i = 0; i < 4; i++) {
		const float mean_cyc = (snap[i].exec_count > 0U)
			? ((float)snap[i].sum_cycles / (float)snap[i].exec_count)
			: 0.0f;
		avg_us[i] = mean_cyc * US_PER_CYCLE;
		max_us[i] = (float)snap[i].max_cycles * US_PER_CYCLE;
		u_avg_pct += (avg_us[i] / periods_us[i]) * 100.0f;
		u_wcet_pct += (max_us[i] / periods_us[i]) * 100.0f;
	}

	printk("STAT mode=%s state=%s tau=%.2fNm ss_ms=%u | "
	       "C1(avg/max)=%.2f/%.2f C2=%.2f/%.2f C3=%.2f/%.2f C4=%.2f/%.2f us | "
	       "U(avg/wcet)=%.2f%%/%.2f%% | miss=%u/%u/%u/%u | SPI=%u/%u CANrx=%u/%u/%u\n",
	       (g_ctx.bench_flags & BENCH_FLAG_LOADED) ? "LOADED" : "IDLE",
	       cps_state_name(g_ctx.fsm.state),
	       (double)g_ctx.fsm.tau_cmd_nm,
	       g_ctx.fsm.last_safestop_elapsed_ms,
	       (double)avg_us[0], (double)max_us[0],
	       (double)avg_us[1], (double)max_us[1],
	       (double)avg_us[2], (double)max_us[2],
	       (double)avg_us[3], (double)max_us[3],
	       (double)u_avg_pct, (double)u_wcet_pct,
	       snap[0].deadline_misses, snap[1].deadline_misses,
	       snap[2].deadline_misses, snap[3].deadline_misses,
	       g_ctx.spi_ok, g_ctx.spi_err,
	       g_ctx.can1.rx_ok, g_ctx.can2.rx_ok, g_ctx.can3.rx_ok);
}

int main(void)
{
	int prev_btn = 0;

	dwt_cyccnt_enable();
	cps_fsm_init(&g_ctx.fsm);
	(void)init_peripherals();

	printk("\n=== CPS Joint Node DUT (Nucleo #1, STM32H723ZG, Zephyr) ===\n");
	printk("M1_OUT=PD14(D10) SPI1=PB5<->PA6 ADC1=PA3 FDCAN1/2/3=loopback\n");
	printk("Cmds: [0]=IDLE [1]=LOADED [2]=M5_ChA [3]=M6_Sig1 [4]=Sig0 [s]=Start [r]=Reset\n");

	/* Lower main thread priority below T1..T4 (prio 1..4) before starting RM timers */
	k_thread_priority_set(k_current_get(), 10);

	/* Start the 4 staggered/periodic Rate-Monotonic release timers */
	k_timer_start(&t1_timer, K_MSEC(T1_PERIOD_MS), K_MSEC(T1_PERIOD_MS));
	k_timer_start(&t2_timer, K_MSEC(T2_PERIOD_MS), K_MSEC(T2_PERIOD_MS));
	k_timer_start(&t3_timer, K_MSEC(T3_PERIOD_MS), K_MSEC(T3_PERIOD_MS));
	k_timer_start(&t4_timer, K_MSEC(T4_PERIOD_MS), K_MSEC(T4_PERIOD_MS));

	uint32_t loop_ticks = 0U;
	while (true) {
		handle_console_commands();

		if (gpio_is_ready_dt(&user_btn)) {
			const int btn = gpio_pin_get_dt(&user_btn);
			if (btn == 1 && prev_btn == 0) {
				g_ctx.bench_flags ^= BENCH_FLAG_LOADED;
				printk("[BTN] Mode -> %s\n",
				       (g_ctx.bench_flags & BENCH_FLAG_LOADED) ? "LOADED" : "IDLE");
			}
			prev_btn = btn;
		}

		if ((loop_ticks % 20U) == 0U) {
			print_telemetry_1hz();
		}

		loop_ticks++;
		k_msleep(50);
	}

	return 0;
}
