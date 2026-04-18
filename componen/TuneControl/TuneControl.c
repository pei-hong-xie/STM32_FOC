#include "TuneControl.h"

#include <string.h>

#include "stm32g4xx_hal.h"

#include "../CDCTL/CDCTL.h"
#include "../Current_Sensor/Current_Sensor.h"
#include "../Debug/Debug.h"
#include "../DRV8323RS/DRV8323RS.h"
#include "../FOC/Current_Loop.h"
#include "../FOC/Speed_Loop.h"
#include "../cdnet/core/cdnet_core.h"

#define TUNECTL_SPEED_KP_MIN              0.0f
#define TUNECTL_SPEED_KP_MAX              5.0f
#define TUNECTL_SPEED_KI_MIN              0.0f
#define TUNECTL_SPEED_KI_MAX              500.0f
#define TUNECTL_SPEED_KD_MIN              0.0f
#define TUNECTL_SPEED_KD_MAX              2.0f
#define TUNECTL_SPEED_TARGET_RPM_MIN      (-5000.0f)
#define TUNECTL_SPEED_TARGET_RPM_MAX      5000.0f
#define TUNECTL_SPEED_ACCEL_RPM_S_MIN     1.0f
#define TUNECTL_SPEED_ACCEL_RPM_S_MAX     20000.0f
#define TUNECTL_SPEED_IQ_LIMIT_MIN        1.0f
#define TUNECTL_SPEED_IQ_LIMIT_MAX        3000.0f
#define TUNECTL_TX_PRIORITY_WINDOW_MS     250U

typedef struct
{
    CurrentLoop_Mode mode;
    float speed_kp;
    float speed_ki;
    float speed_kd;
    float speed_iq_limit;
    float speed_target_rpm;
    float speed_accel_rpm_s;
} TuneControl_Params;

static cdn_sock_t g_sock;
static cdn_ns_t *g_ns;
static uint8_t g_sock_bound;
static TuneControl_Params g_defaults;
static TuneControl_Params g_previous_safe;
static uint8_t g_previous_safe_valid;
static uint32_t g_last_apply_ms;
static uint16_t g_apply_seq;
static uint32_t g_tx_priority_until_ms;

static float TuneControl_Clamp(float value, float min_value, float max_value)
{
    if (value < min_value)
    {
        return min_value;
    }
    if (value > max_value)
    {
        return max_value;
    }
    return value;
}

static uint8_t TuneControl_IsFaultLocked(void)
{
    return DRV8323RS_FaultActive() ? 1U : 0U;
}

static void TuneControl_ReadParams(TuneControl_Params *out)
{
    CurrentLoop_TuneState state;

    if (out == NULL)
    {
        return;
    }

    CurrentLoop_GetTuneState(&state);
    out->mode = state.mode;
    out->speed_kp = state.speed_kp;
    out->speed_ki = state.speed_ki;
    out->speed_kd = state.speed_kd;
    out->speed_iq_limit = state.speed_iq_limit;
    out->speed_target_rpm = state.speed_target_rpm_cmd;
    out->speed_accel_rpm_s = state.speed_accel_rpm_s;
}

static uint8_t TuneControl_ApplyParams(const TuneControl_Params *params)
{
    uint8_t clamped = 0U;
    TuneControl_Params applied;

    if (params == NULL)
    {
        return TUNECTL_STATUS_INVALID;
    }

    applied = *params;
    if (applied.mode != CURRENT_LOOP_MODE_CURRENT && applied.mode != CURRENT_LOOP_MODE_SPEED)
    {
        applied.mode = CURRENT_LOOP_MODE_SPEED;
        clamped = 1U;
    }

    if (applied.speed_kp != TuneControl_Clamp(applied.speed_kp, TUNECTL_SPEED_KP_MIN, TUNECTL_SPEED_KP_MAX))
    {
        applied.speed_kp = TuneControl_Clamp(applied.speed_kp, TUNECTL_SPEED_KP_MIN, TUNECTL_SPEED_KP_MAX);
        clamped = 1U;
    }
    if (applied.speed_ki != TuneControl_Clamp(applied.speed_ki, TUNECTL_SPEED_KI_MIN, TUNECTL_SPEED_KI_MAX))
    {
        applied.speed_ki = TuneControl_Clamp(applied.speed_ki, TUNECTL_SPEED_KI_MIN, TUNECTL_SPEED_KI_MAX);
        clamped = 1U;
    }
    if (applied.speed_kd != TuneControl_Clamp(applied.speed_kd, TUNECTL_SPEED_KD_MIN, TUNECTL_SPEED_KD_MAX))
    {
        applied.speed_kd = TuneControl_Clamp(applied.speed_kd, TUNECTL_SPEED_KD_MIN, TUNECTL_SPEED_KD_MAX);
        clamped = 1U;
    }
    if (applied.speed_target_rpm != TuneControl_Clamp(applied.speed_target_rpm, TUNECTL_SPEED_TARGET_RPM_MIN, TUNECTL_SPEED_TARGET_RPM_MAX))
    {
        applied.speed_target_rpm = TuneControl_Clamp(applied.speed_target_rpm, TUNECTL_SPEED_TARGET_RPM_MIN, TUNECTL_SPEED_TARGET_RPM_MAX);
        clamped = 1U;
    }
    if (applied.speed_accel_rpm_s != TuneControl_Clamp(applied.speed_accel_rpm_s, TUNECTL_SPEED_ACCEL_RPM_S_MIN, TUNECTL_SPEED_ACCEL_RPM_S_MAX))
    {
        applied.speed_accel_rpm_s = TuneControl_Clamp(applied.speed_accel_rpm_s, TUNECTL_SPEED_ACCEL_RPM_S_MIN, TUNECTL_SPEED_ACCEL_RPM_S_MAX);
        clamped = 1U;
    }
    if (applied.speed_iq_limit != TuneControl_Clamp(applied.speed_iq_limit, TUNECTL_SPEED_IQ_LIMIT_MIN, TUNECTL_SPEED_IQ_LIMIT_MAX))
    {
        applied.speed_iq_limit = TuneControl_Clamp(applied.speed_iq_limit, TUNECTL_SPEED_IQ_LIMIT_MIN, TUNECTL_SPEED_IQ_LIMIT_MAX);
        clamped = 1U;
    }

    CurrentLoop_SetMode(applied.mode);
    CurrentLoop_SetSpeedPid(applied.speed_kp, applied.speed_ki, applied.speed_kd);
    CurrentLoop_SetSpeedIqLimit(applied.speed_iq_limit);
    CurrentLoop_SetSpeedAccelRpm(applied.speed_accel_rpm_s);
    CurrentLoop_SetSpeedTargetRpm(applied.speed_target_rpm);

    return clamped ? TUNECTL_STATUS_APPLIED_CLAMPED : TUNECTL_STATUS_OK;
}

static uint8_t TuneControl_GetFlags(const CurrentLoop_TuneState *state)
{
    uint8_t flags = 0U;

    if (state == NULL)
    {
        return 0U;
    }

    if (state->speed_enabled != 0U)
    {
        flags |= TUNECTL_FLAG_SPEED_ENABLED;
    }
    if (state->fault_active != 0U)
    {
        flags |= TUNECTL_FLAG_FAULT_ACTIVE;
    }
    return flags;
}

static void TuneControl_SendState(cdn_pkt_t *pkt, uint8_t status, uint8_t last_cmd)
{
    CurrentLoop_TuneState state;
    TuneControl_StatePacket reply;

    if (pkt == NULL)
    {
        return;
    }

    CurrentLoop_GetTuneState(&state);
    pkt->dst = pkt->src;
    cdn_pkt_prepare(&g_sock, pkt);

    memset(&reply, 0, sizeof(reply));
    reply.type = TUNECTL_PKT_STATE;
    reply.status = status;
    reply.mode = (uint8_t)state.mode;
    reply.flags = TuneControl_GetFlags(&state);
    reply.last_cmd = last_cmd;
    reply.apply_seq = g_apply_seq;
    reply.speed_kp = state.speed_kp;
    reply.speed_ki = state.speed_ki;
    reply.speed_kd = state.speed_kd;
    reply.speed_iq_limit = state.speed_iq_limit;
    reply.speed_target_rpm_cmd = state.speed_target_rpm_cmd;
    reply.speed_target_rpm = state.speed_target_rpm;
    reply.speed_accel_rpm_s = state.speed_accel_rpm_s;
    reply.speed_measured_rpm = state.speed_measured_rpm;
    reply.speed_iq_ref = state.speed_iq_ref;
    reply.id_target = state.id_target;
    reply.iq_target = state.iq_target;
    reply.id_meas = state.id_meas;
    reply.iq_meas = state.iq_meas;
    reply.bus_voltage = state.bus_voltage;

    memcpy(pkt->dat, &reply, sizeof(reply));
    pkt->len = (uint8_t)sizeof(reply);
    cdn_sock_sendto(&g_sock, pkt);
}

static uint8_t TuneControl_CanApplyNow(void)
{
    uint32_t now = HAL_GetTick();
    return (uint32_t)(now - g_last_apply_ms) >= TUNECTL_MIN_APPLY_INTERVAL_MS;
}

static void TuneControl_RequestTxPriority(uint32_t duration_ms)
{
    uint32_t now = HAL_GetTick();
    uint32_t until = now + duration_ms;

    if ((int32_t)(until - g_tx_priority_until_ms) > 0)
    {
        g_tx_priority_until_ms = until;
    }
}

static void TuneControl_MarkApplied(void)
{
    g_last_apply_ms = HAL_GetTick();
    g_apply_seq++;
}

static uint8_t TuneControl_ApplyPidCommand(const TuneControl_SetSpeedPidPacket *cmd)
{
    TuneControl_Params current;

    TuneControl_ReadParams(&current);
    g_previous_safe = current;
    g_previous_safe_valid = 1U;

    current.speed_kp = cmd->kp;
    current.speed_ki = cmd->ki;
    current.speed_kd = cmd->kd;
    return TuneControl_ApplyParams(&current);
}

static uint8_t TuneControl_ApplyCfgCommand(const TuneControl_SetSpeedCfgPacket *cmd)
{
    TuneControl_Params current;

    TuneControl_ReadParams(&current);
    g_previous_safe = current;
    g_previous_safe_valid = 1U;

    if ((cmd->apply_mask & TUNECTL_CFG_APPLY_MODE) != 0U)
    {
        current.mode = (CurrentLoop_Mode)cmd->mode;
    }
    if ((cmd->apply_mask & TUNECTL_CFG_APPLY_TARGET_RPM) != 0U)
    {
        current.speed_target_rpm = cmd->target_rpm;
    }
    if ((cmd->apply_mask & TUNECTL_CFG_APPLY_ACCEL_RPM_S) != 0U)
    {
        current.speed_accel_rpm_s = cmd->accel_rpm_s;
    }
    if ((cmd->apply_mask & TUNECTL_CFG_APPLY_IQ_LIMIT) != 0U)
    {
        current.speed_iq_limit = cmd->iq_limit;
    }

    return TuneControl_ApplyParams(&current);
}

static void TuneControl_ProcessCommand(cdn_pkt_t *pkt)
{
    uint8_t cmd = 0U;
    uint8_t status = TUNECTL_STATUS_INVALID;

    if (pkt == NULL)
    {
        return;
    }

    TuneControl_RequestTxPriority(TUNECTL_TX_PRIORITY_WINDOW_MS);

    if (pkt->len == 0U)
    {
        TuneControl_SendState(pkt, TUNECTL_STATUS_OK, TUNECTL_CMD_GET_STATE);
        return;
    }

    cmd = pkt->dat[0];

    switch (cmd)
    {
    case TUNECTL_CMD_GET_STATE:
        status = TUNECTL_STATUS_OK;
        break;

    case TUNECTL_CMD_SET_SPEED_PID:
        if (pkt->len != sizeof(TuneControl_SetSpeedPidPacket))
        {
            status = TUNECTL_STATUS_INVALID;
            break;
        }
        if (TuneControl_IsFaultLocked() != 0U)
        {
            status = TUNECTL_STATUS_FAULT_LOCKED;
            break;
        }
        if (TuneControl_CanApplyNow() == 0U)
        {
            status = TUNECTL_STATUS_RATE_LIMIT;
            break;
        }
        status = TuneControl_ApplyPidCommand((const TuneControl_SetSpeedPidPacket *)pkt->dat);
        TuneControl_MarkApplied();
        Debug("tunectl: set pid status=%u src=%02X:%u\r\n", status, pkt->src.addr[2], pkt->src.port);
        break;

    case TUNECTL_CMD_SET_SPEED_CFG:
        if (pkt->len != sizeof(TuneControl_SetSpeedCfgPacket))
        {
            status = TUNECTL_STATUS_INVALID;
            break;
        }
        if (TuneControl_IsFaultLocked() != 0U)
        {
            status = TUNECTL_STATUS_FAULT_LOCKED;
            break;
        }
        if (TuneControl_CanApplyNow() == 0U)
        {
            status = TUNECTL_STATUS_RATE_LIMIT;
            break;
        }
        status = TuneControl_ApplyCfgCommand((const TuneControl_SetSpeedCfgPacket *)pkt->dat);
        TuneControl_MarkApplied();
        Debug("tunectl: set cfg status=%u src=%02X:%u mask=0x%04X\r\n",
              status,
              pkt->src.addr[2],
              pkt->src.port,
              ((const TuneControl_SetSpeedCfgPacket *)pkt->dat)->apply_mask);
        break;

    case TUNECTL_CMD_ROLLBACK:
        if (g_previous_safe_valid == 0U)
        {
            status = TUNECTL_STATUS_INVALID;
            break;
        }
        status = TuneControl_ApplyParams(&g_previous_safe);
        TuneControl_MarkApplied();
        Debug("tunectl: rollback status=%u src=%02X:%u\r\n", status, pkt->src.addr[2], pkt->src.port);
        break;

    case TUNECTL_CMD_RESTORE_DEFAULT:
        status = TuneControl_ApplyParams(&g_defaults);
        TuneControl_MarkApplied();
        Debug("tunectl: restore default status=%u src=%02X:%u\r\n", status, pkt->src.addr[2], pkt->src.port);
        break;

    default:
        status = TUNECTL_STATUS_INVALID;
        break;
    }

    TuneControl_SendState(pkt, status, cmd);
}

void TuneControl_Init(void)
{
    memset(&g_sock, 0, sizeof(g_sock));
    g_ns = CDCTL_GetNamespace();
    g_sock_bound = 0U;
    g_previous_safe_valid = 0U;
    g_last_apply_ms = 0U;
    g_apply_seq = 0U;
    g_tx_priority_until_ms = 0U;

    g_defaults.mode = CURRENT_LOOP_DEFAULT_MODE;
    g_defaults.speed_kp = SPEED_LOOP_DEFAULT_KP;
    g_defaults.speed_ki = SPEED_LOOP_DEFAULT_KI;
    g_defaults.speed_kd = SPEED_LOOP_DEFAULT_KD;
    g_defaults.speed_iq_limit = CURRENT_LOOP_DEFAULT_SPEED_IQ_LIMIT;
    g_defaults.speed_target_rpm = CURRENT_LOOP_DEFAULT_DIR * CURRENT_LOOP_DEFAULT_SPEED_TARGET_RPM;
    g_defaults.speed_accel_rpm_s = CURRENT_LOOP_DEFAULT_SPEED_ACCEL_RPM_S;

    TuneControl_ReadParams(&g_previous_safe);
    g_previous_safe_valid = 1U;

    if (g_ns == NULL)
    {
        Debug("tunectl: init failed, namespace null\r\n");
        return;
    }

    g_sock.port = TUNECTL_PORT;
    g_sock.ns = g_ns;
    g_sock_bound = (cdn_sock_bind(&g_sock) == 0) ? 1U : 0U;
    Debug("tunectl: init ns=%p bind=%u port=%u\r\n", (void *)g_ns, g_sock_bound, g_sock.port);
}

void TuneControl_Service(void)
{
    cdn_pkt_t *pkt;

    if (g_sock_bound == 0U)
    {
        return;
    }

    while ((pkt = cdn_sock_recvfrom(&g_sock)) != NULL)
    {
        TuneControl_ProcessCommand(pkt);
    }
}

uint8_t TuneControl_TxPriorityActive(void)
{
    uint32_t now = HAL_GetTick();
    return (uint8_t)((int32_t)(g_tx_priority_until_ms - now) > 0 ? 1U : 0U);
}
