#include "state_machine.h"

#include <stddef.h>

static float clampf(float val, float lo, float hi)
{
	if (val < lo) {
		return lo;
	}
	if (val > hi) {
		return hi;
	}
	return val;
}

static void transition_to(cps_fsm_ctx_t *ctx, cps_state_t next)
{
	if (ctx->state != next) {
		ctx->state = next;
		ctx->transitions_count++;
	}
}

static void enter_safe_stop(cps_fsm_ctx_t *ctx, const cps_fsm_inputs_t *in)
{
	ctx->safestop_ticks = 0U;
	ctx->stop_completed = false;
	ctx->tau_safestop_start_nm = ctx->tau_cmd_nm;
	/* Eq. (4): sigma=1 (loaded / ambiguous) ramps down over T_hold; sigma=0 cuts immediately */
	ctx->active_ramp = in->loaded_sigma;
	transition_to(ctx, CPS_STATE_SAFE_STOP);
}

void cps_fsm_init(cps_fsm_ctx_t *ctx)
{
	if (ctx == NULL) {
		return;
	}
	ctx->state = CPS_STATE_INIT;
	ctx->active_ramp = false;
	ctx->stop_completed = false;
	ctx->degraded_ticks = 0U;
	ctx->safestop_ticks = 0U;
	ctx->tau_safestop_start_nm = 0.0f;
	ctx->tau_cmd_nm = 0.0f;
	ctx->transitions_count = 0U;
	ctx->last_safestop_elapsed_ms = 0U;
}

float cps_compute_impedance_torque(const cps_imp_inputs_t *in)
{
	const float e_q = in->q_ref_rad - in->q_rad;
	const float e_dq = in->dq_ref_rad_s - in->dq_rad_s;
	const float raw_tau = (in->kp_nm_rad * e_q) + (in->kd_nms_rad * e_dq) + in->tau_ff_nm;

	return clampf(raw_tau, -CPS_TAU_MAX_NM, CPS_TAU_MAX_NM);
}

float cps_fsm_step_200hz(cps_fsm_ctx_t *ctx,
			 const cps_fsm_inputs_t *in,
			 const cps_imp_inputs_t *imp)
{
	if (ctx == NULL || in == NULL || imp == NULL) {
		return 0.0f;
	}

	const bool critical_fault = in->fault_drv || in->fault_sensor || in->fault_uv_ov;
	const bool both_channels_down = in->fault_ch_a && in->fault_ch_b;
	const bool single_channel_down = (in->fault_ch_a != in->fault_ch_b);

	switch (ctx->state) {
	case CPS_STATE_INIT:
		ctx->tau_cmd_nm = 0.0f;
		if (!critical_fault && !both_channels_down) {
			transition_to(ctx, CPS_STATE_STANDBY);
		}
		break;

	case CPS_STATE_STANDBY:
		ctx->tau_cmd_nm = 0.0f;
		ctx->degraded_ticks = 0U;
		if (critical_fault) {
			transition_to(ctx, CPS_STATE_FAULT);
		} else if (in->start_cmd && !in->fault_ch_a && !in->fault_ch_b) {
			transition_to(ctx, CPS_STATE_ACTIVE);
		} else if (in->start_cmd && single_channel_down) {
			transition_to(ctx, CPS_STATE_DEGRADED);
		}
		break;

	case CPS_STATE_ACTIVE:
		if (critical_fault || both_channels_down) {
			enter_safe_stop(ctx, in);
		} else if (single_channel_down) {
			ctx->degraded_ticks = 0U;
			transition_to(ctx, CPS_STATE_DEGRADED);
			ctx->tau_cmd_nm = cps_compute_impedance_torque(imp);
		} else if (!in->start_cmd) {
			ctx->tau_cmd_nm = 0.0f;
			transition_to(ctx, CPS_STATE_STANDBY);
		} else {
			ctx->tau_cmd_nm = cps_compute_impedance_torque(imp);
		}
		break;

	case CPS_STATE_DEGRADED:
		if (critical_fault || both_channels_down) {
			enter_safe_stop(ctx, in);
		} else if (!in->fault_ch_a && !in->fault_ch_b) {
			ctx->degraded_ticks = 0U;
			transition_to(ctx, in->start_cmd ? CPS_STATE_ACTIVE : CPS_STATE_STANDBY);
			ctx->tau_cmd_nm = in->start_cmd ? cps_compute_impedance_torque(imp) : 0.0f;
		} else {
			/* Local impedance control stays alive during single-channel loss */
			ctx->degraded_ticks++;
			ctx->tau_cmd_nm = cps_compute_impedance_torque(imp);
		}
		break;

	case CPS_STATE_SAFE_STOP: {
		if (!ctx->active_ramp) {
			/* sigma = 0 (unloaded): immediate zero torque */
			ctx->tau_cmd_nm = 0.0f;
			ctx->last_safestop_elapsed_ms = CPS_CTRL_PERIOD_MS;
			ctx->stop_completed = true;
			transition_to(ctx, CPS_STATE_FAULT);
		} else {
			/* sigma = 1 (loaded / conservative tie-break): linear ramp over T_hold */
			const uint32_t hold_ticks = CPS_HOLD_TIME_MS / CPS_CTRL_PERIOD_MS;
			ctx->safestop_ticks++;
			if (ctx->safestop_ticks >= hold_ticks) {
				ctx->tau_cmd_nm = 0.0f;
				ctx->last_safestop_elapsed_ms = ctx->safestop_ticks * CPS_CTRL_PERIOD_MS;
				ctx->stop_completed = true;
				transition_to(ctx, CPS_STATE_FAULT);
			} else {
				const float rem = 1.0f - ((float)ctx->safestop_ticks / (float)hold_ticks);
				const float imp_tau = cps_compute_impedance_torque(imp);
				/* Hold assistive impedance scaled down smoothly to 0 */
				ctx->tau_cmd_nm = 0.5f * (ctx->tau_safestop_start_nm + imp_tau) * rem;
			}
		}
		break;
	}

	case CPS_STATE_FAULT:
		ctx->tau_cmd_nm = 0.0f;
		if (in->reset_cmd && !critical_fault && !both_channels_down && !single_channel_down) {
			transition_to(ctx, CPS_STATE_STANDBY);
		}
		break;

	default:
		ctx->tau_cmd_nm = 0.0f;
		transition_to(ctx, CPS_STATE_FAULT);
		break;
	}

	return ctx->tau_cmd_nm;
}

const char *cps_state_name(cps_state_t state)
{
	switch (state) {
	case CPS_STATE_INIT:
		return "INIT";
	case CPS_STATE_STANDBY:
		return "STANDBY";
	case CPS_STATE_ACTIVE:
		return "ACTIVE";
	case CPS_STATE_DEGRADED:
		return "DEGRADED";
	case CPS_STATE_SAFE_STOP:
		return "SAFE-STOP";
	case CPS_STATE_FAULT:
		return "FAULT";
	default:
		return "UNKNOWN";
	}
}
