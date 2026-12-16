#ifndef CPS_STATE_MACHINE_H
#define CPS_STATE_MACHINE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Discrete states of the joint node (Fig. 4 & UPPAAL model).
 */
typedef enum {
	CPS_STATE_INIT = 0,
	CPS_STATE_STANDBY = 1,
	CPS_STATE_ACTIVE = 2,
	CPS_STATE_DEGRADED = 3,
	CPS_STATE_SAFE_STOP = 4,
	CPS_STATE_FAULT = 5
} cps_state_t;

/**
 * @brief Fault and status flags evaluated on each 200 Hz control tick.
 */
typedef struct {
	bool start_cmd;      /**< Command to enter ACTIVE from STANDBY */
	bool fault_ch_a;     /**< Backbone Channel A heartbeat timeout */
	bool fault_ch_b;     /**< Backbone Channel B heartbeat timeout */
	bool fault_drv;      /**< Local QDD driver/encoder timeout or fault */
	bool fault_sensor;   /**< IMU / load cell / SPI fault */
	bool fault_uv_ov;    /**< Power rail UV/OV or e-stop trip */
	bool loaded_sigma;   /**< Load-state sigma (1 = stance/ambiguous, 0 = swing) */
	bool reset_cmd;      /**< Operator fault reset request (valid in STANDBY/FAULT) */
} cps_fsm_inputs_t;

/**
 * @brief Impedance control inputs & references for Eq. (1).
 */
typedef struct {
	float q_rad;
	float dq_rad_s;
	float q_ref_rad;
	float dq_ref_rad_s;
	float kp_nm_rad;
	float kd_nms_rad;
	float tau_ff_nm;
} cps_imp_inputs_t;

/**
 * @brief Persistent FSM & Safe-Stop ramp controller context.
 */
typedef struct {
	cps_state_t state;
	bool active_ramp;
	bool stop_completed;
	uint32_t degraded_ticks;
	uint32_t safestop_ticks;
	float tau_safestop_start_nm;
	float tau_cmd_nm;
	uint32_t transitions_count;
	uint32_t last_safestop_elapsed_ms;
} cps_fsm_ctx_t;

#define CPS_CTRL_PERIOD_MS   5U   /* T_ctrl = 5 ms (200 Hz) */
#define CPS_DEGR_MAX_MS      200U /* Example recovery dwell before fault reset if needed */
#define CPS_HOLD_TIME_MS     500U /* T_hold = 500 ms linear torque ramp-down when sigma=1 */
#define CPS_TAU_MAX_NM       40.0f

/**
 * @brief Initialize the FSM context into CPS_STATE_INIT.
 */
void cps_fsm_init(cps_fsm_ctx_t *ctx);

/**
 * @brief Compute saturated impedance torque (Eq. 1).
 */
float cps_compute_impedance_torque(const cps_imp_inputs_t *in);

/**
 * @brief Execute one deterministic 200 Hz step of Fig. 4 FSM and Eq. (4) Safe-Stop.
 *
 * @param ctx Persistent FSM context.
 * @param in  Current fault/mode inputs.
 * @param imp Impedance control inputs.
 * @return Output torque command in N*m.
 */
float cps_fsm_step_200hz(cps_fsm_ctx_t *ctx,
			 const cps_fsm_inputs_t *in,
			 const cps_imp_inputs_t *imp);

/**
 * @brief Return short ASCII name for a state.
 */
const char *cps_state_name(cps_state_t state);

#ifdef __cplusplus
}
#endif

#endif /* CPS_STATE_MACHINE_H */
