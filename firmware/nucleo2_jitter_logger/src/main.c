#include "stm32h7xx_hal.h"
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * NUCLEO-H723ZG #2 — Medidor externo de jitter (TIM2 Input Capture 32 bits).
 * - Entrada: PA0 (CN10 pino 29, TIM2_CH1, AF1), captura em ambas as bordas.
 * - Clock do TIM2: 200 MHz (5,0 ns/tick = 200 ticks/us), derivado do HSI (64 MHz).
 * - Saida CSV pela USART3 (PD8/PD9, ST-LINK VCP @ 115200 baud).
 * - Botao USER (PC13) ou caractere 'r' via serial reinicia a contagem de amostras.
 */

#define RING_SIZE 4096U
#define RING_MASK (RING_SIZE - 1U)
#define NOMINAL_PERIOD_NS 5000000LL /* 5 ms = 200 Hz */

static TIM_HandleTypeDef htim2;
static UART_HandleTypeDef huart3;

static volatile uint32_t cap_ring[RING_SIZE];
static volatile uint16_t ring_head = 0U;
static volatile uint16_t ring_tail = 0U;
static volatile uint32_t ring_overflow = 0U;

static void Error_Handler(void) {
    __disable_irq();
    while (1) {
    }
}

static void SystemClock_Config(void) {
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {
    }

    /* HSE bypass 8 MHz (ST-LINK MCO) -> /2 = 4 MHz -> *200 = 800 MHz VCO -> /2 = 400 MHz SYSCLK */
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_BYPASS;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 2U;
    osc.PLL.PLLN = 200U;
    osc.PLL.PLLP = 2U;
    osc.PLL.PLLQ = 4U;
    osc.PLL.PLLR = 2U;
    osc.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
    osc.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
    osc.PLL.PLLFRACN = 0U;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        Error_Handler();
    }

    /* HCLK = 200 MHz, APB1 = 100 MHz -> TIM2CLK = 2 * APB1 = 200 MHz */
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_D1PCLK1 | RCC_CLOCKTYPE_PCLK1 |
                    RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_D3PCLK1;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.SYSCLKDivider = RCC_SYSCLK_DIV1;
    clk.AHBCLKDivider = RCC_HCLK_DIV2;
    clk.APB3CLKDivider = RCC_APB3_DIV2;
    clk.APB1CLKDivider = RCC_APB1_DIV2;
    clk.APB2CLKDivider = RCC_APB2_DIV2;
    clk.APB4CLKDivider = RCC_APB4_DIV2;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_4) != HAL_OK) {
        Error_Handler();
    }
}

static void GPIO_Init(void) {
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* LD1 verde (PB0) e LD3 vermelho (PE1 opcional via GPIOB/E) */
    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &gpio);

    /* Botao azul B1 (PC13, ativo em nivel alto na NUCLEO-H723ZG) */
    gpio.Pin = GPIO_PIN_13;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOC, &gpio);
}

static void USART3_Init(void) {
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_USART3_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF7_USART3;
    HAL_GPIO_Init(GPIOD, &gpio);

    huart3.Instance = USART3;
    huart3.Init.BaudRate = 115200U;
    huart3.Init.WordLength = UART_WORDLENGTH_8B;
    huart3.Init.StopBits = UART_STOPBITS_1;
    huart3.Init.Parity = UART_PARITY_NONE;
    huart3.Init.Mode = UART_MODE_TX_RX;
    huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart3.Init.OverSampling = UART_OVERSAMPLING_16;
    huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart3.Init.ClockPrescaler = UART_PRESCALER_DIV1;
    huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&huart3) != HAL_OK) {
        Error_Handler();
    }
}

static void TIM2_IC_Init(void) {
    GPIO_InitTypeDef gpio = {0};
    TIM_IC_InitTypeDef ic = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    /* PA0 -> TIM2_CH1 (AF1) */
    gpio.Pin = GPIO_PIN_0;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_PULLDOWN;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF1_TIM2;
    HAL_GPIO_Init(GPIOA, &gpio);

    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 0U;
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 0xFFFFFFFFU;
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_IC_Init(&htim2) != HAL_OK) {
        Error_Handler();
    }

    ic.ICPolarity = TIM_INPUTCHANNELPOLARITY_BOTHEDGE;
    ic.ICSelection = TIM_ICSELECTION_DIRECTTI;
    ic.ICPrescaler = TIM_ICPSC_DIV1;
    ic.ICFilter = 2U;
    if (HAL_TIM_IC_ConfigChannel(&htim2, &ic, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }

    HAL_NVIC_SetPriority(TIM2_IRQn, 0U, 0U);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    if (HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
}

static void uart_puts(const char *s) {
    HAL_UART_Transmit(&huart3, (uint8_t *)s, (uint16_t)strlen(s), 100U);
}

static void send_header(void) {
    char buf[128];
    uint32_t pclk1 = HAL_RCC_GetPCLK1Freq();
    uint32_t tim2_clk = pclk1 * 2U; /* APB1 prescaler != 1 -> x2 */
    snprintf(buf, sizeof(buf),
             "# CPS_JITTER_LOGGER\r\n# TIM2_CLK_HZ=%lu\r\nidx,dt_us,jitter_us\r\n",
             (unsigned long)tim2_clk);
    uart_puts(buf);
}

void SysTick_Handler(void) {
    HAL_IncTick();
}

void TIM2_IRQHandler(void) {
    HAL_TIM_IRQHandler(&htim2);
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        uint32_t val = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        uint16_t next = (uint16_t)((ring_head + 1U) & RING_MASK);
        if (next != ring_tail) {
            cap_ring[ring_head] = val;
            ring_head = next;
        } else {
            ring_overflow++;
        }
    }
}

int main(void) {
    bool has_prev = false;
    uint32_t prev_cap = 0U;
    uint32_t sample_idx = 0U;
    uint32_t last_overflow_reported = 0U;
    GPIO_PinState prev_btn = GPIO_PIN_RESET;
    char line[96];

    HAL_Init();
    SystemClock_Config();
    GPIO_Init();
    USART3_Init();
    TIM2_IC_Init();

    send_header();

    while (1) {
        /* Verifica reset pelo botao B1 (PC13) ou caractere 'r'/'R' na serial */
        bool do_reset = false;
        GPIO_PinState btn = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
        if (btn == GPIO_PIN_SET && prev_btn == GPIO_PIN_RESET) {
            do_reset = true;
        }
        prev_btn = btn;

        uint8_t rx_ch = 0U;
        if (HAL_UART_Receive(&huart3, &rx_ch, 1U, 0U) == HAL_OK) {
            if (rx_ch == 'r' || rx_ch == 'R') {
                do_reset = true;
            }
        }

        if (do_reset) {
            __disable_irq();
            ring_tail = ring_head;
            ring_overflow = 0U;
            __enable_irq();
            has_prev = false;
            sample_idx = 0U;
            last_overflow_reported = 0U;
            send_header();
            HAL_Delay(50U);
            continue;
        }

        while (ring_tail != ring_head) {
            uint32_t cap = cap_ring[ring_tail];
            ring_tail = (uint16_t)((ring_tail + 1U) & RING_MASK);

            if (!has_prev) {
                prev_cap = cap;
                has_prev = true;
                continue;
            }

            uint32_t dt_ticks = cap - prev_cap;
            prev_cap = cap;

            /* TIM2 = 200 MHz -> 5 ns por tick */
            uint64_t dt_ns = (uint64_t)dt_ticks * 5ULL;
            int64_t jitter_ns = (int64_t)dt_ns - NOMINAL_PERIOD_NS;

            uint64_t dt_us_int = dt_ns / 1000ULL;
            uint32_t dt_us_frac = (uint32_t)(dt_ns % 1000ULL);

            char jsign = (jitter_ns < 0) ? '-' : '+';
            uint64_t abs_j = (jitter_ns < 0) ? (uint64_t)(-jitter_ns) : (uint64_t)jitter_ns;
            uint64_t j_int = abs_j / 1000ULL;
            uint32_t j_frac = (uint32_t)(abs_j % 1000ULL);

            snprintf(line, sizeof(line), "%lu,%lu.%03lu,%c%lu.%03lu\r\n",
                     (unsigned long)sample_idx,
                     (unsigned long)dt_us_int, (unsigned long)dt_us_frac,
                     jsign, (unsigned long)j_int, (unsigned long)j_frac);
            uart_puts(line);

            sample_idx++;
            if ((sample_idx % 200U) == 0U) {
                HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
            }
        }

        if (ring_overflow != last_overflow_reported) {
            last_overflow_reported = ring_overflow;
            snprintf(line, sizeof(line), "# OVERFLOW=%lu\r\n",
                     (unsigned long)last_overflow_reported);
            uart_puts(line);
        }
    }
}
