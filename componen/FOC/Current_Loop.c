#include "Current_Loop.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "stm32g4xx_hal.h"
#include "../DRV8323RS/DRV8323RS.h"
#include "../TLE5012B/TLE5012B.h"
#include "../WaveTrace/WaveTrace.h"
#include "Speed_Loop.h"

static const CurrentLoop_CalibConfig g_calib_cfg =
{
    .adc_samples = 200U,
    .adc_delay_ms = 1U,
    .align_ms = 500U,
    .angle_samples = 100U,
    .angle_delay_ms = 2U,
    .voltage = 350.0f,
    .angle_step_elec = 0x4000U
};

#define CURRENT_LOOP_DEADTIME_PWM_DUTY 20.0f
#define CURRENT_LOOP_DEADTIME_CUR_THRESHOLD 100.0f
#define CURRENT_LOOP_ADC_SWITCH_THRESHOLD_RATIO 0.5f
#define CURRENT_LOOP_VOLTAGE_RATIO_MIN 0.1f
#define CURRENT_LOOP_CALIB_LOG_MAX 220U

static uint8_t g_motor_wire_swap;
static CurrentLoop_State g_loop;
static PID_Handle g_pid_d;
static PID_Handle g_pid_q;
static uint8_t g_loop_enabled;
static CurrentLoop_Mode g_loop_mode;
static FOC_ABC g_last_v_abc;
static char g_calib_log[CURRENT_LOOP_CALIB_LOG_MAX];
static size_t g_calib_log_len;

static uint32_t CurrentLoop_ClampDuty(int32_t duty, uint32_t period)
{
    if (period == 0U)
    {
        return 0U;
    }
    if (duty < 1)
    {
        return 1U;
    }
    if ((uint32_t)duty > period)
    {
        return period;
    }
    return (uint32_t)duty;
}

static float CurrentLoop_GetVoltageRatio(void)
{
    float v_nom = Current_Sensor_GetBusVoltageNominal();
    if (v_nom <= 0.0f)
    {
        return 1.0f;
    }

    float ratio = Current_Sensor_GetBusVoltage() / v_nom;
    if (ratio < CURRENT_LOOP_VOLTAGE_RATIO_MIN)
    {
        ratio = CURRENT_LOOP_VOLTAGE_RATIO_MIN;
    }
    return ratio;
}

static void CurrentLoop_ApplyDeadtimeComp(FOC_ABC *v_abc, int16_t ia, int16_t ib, int16_t ic)
{
    if (v_abc == NULL)
    {
        return;
    }

    int16_t currents[3] = { ia, ib, ic };
    float *phases[3] = { &v_abc->a, &v_abc->b, &v_abc->c };
    for (uint8_t idx = 0; idx < 3U; idx++)
    {
        float current = (float)currents[idx];
        float comp = CURRENT_LOOP_DEADTIME_PWM_DUTY *
                     fminf(fabsf(current) / CURRENT_LOOP_DEADTIME_CUR_THRESHOLD, 1.0f);
        *phases[idx] += (current >= 0.0f) ? comp : -comp;
    }
}

static void CurrentLoop_LogReset(void)
{
    g_calib_log_len = 0U;
    g_calib_log[0] = '\0';
}

static void CurrentLoop_LogAppend(const char *fmt, ...)
{
    if (g_calib_log_len >= (sizeof(g_calib_log) - 1U))
    {
        return;
    }

    va_list args;
    va_start(args, fmt);
    int written = vsnprintf(g_calib_log + g_calib_log_len,
                            sizeof(g_calib_log) - g_calib_log_len,
                            fmt, args);
    va_end(args);

    if (written < 0)
    {
        return;
    }

    size_t avail = sizeof(g_calib_log) - g_calib_log_len;
    if ((size_t)written >= avail)
    {
        g_calib_log_len = sizeof(g_calib_log) - 1U;
    }
    else
    {
        g_calib_log_len += (size_t)written;
    }
    g_calib_log[g_calib_log_len] = '\0';
}

static void CurrentLoop_ApplyVoltage(float v_d, float v_q, uint16_t angle_elec)
{
    float angle = (float)angle_elec * (6.2831853071795864769f / 65536.0f);
    float s = sinf(angle);
    float c = cosf(angle);

    FOC_DQ v_dq = { .d = v_d, .q = v_q };
    FOC_AlphaBeta v_ab;
    FOC_InvPark(&v_dq, s, c, &v_ab);

    FOC_ABC v_abc;
    FOC_Svpwm(&v_ab, (float)g_loop.pwm_limit, &v_abc);

    uint32_t period = Get_Auto_Reload_Registers();
    uint32_t duty_a = CurrentLoop_ClampDuty((int32_t)((float)g_loop.pwm_center - v_abc.a), period);
    uint32_t duty_b = CurrentLoop_ClampDuty((int32_t)((float)g_loop.pwm_center - v_abc.b), period);
    uint32_t duty_c = CurrentLoop_ClampDuty((int32_t)((float)g_loop.pwm_center - v_abc.c), period);

    if (g_motor_wire_swap != 0U)
    {
        uint32_t temp = duty_a;
        duty_a = duty_b;
        duty_b = temp;
    }

    PWM_SetDutyTicks(PWM_CH_A, duty_a);
    PWM_SetDutyTicks(PWM_CH_B, duty_b);
    PWM_SetDutyTicks(PWM_CH_C, duty_c);

    float v_norm = sqrtf(v_ab.alpha * v_ab.alpha + v_ab.beta * v_ab.beta);
    if (v_norm >= (float)g_loop.pwm_limit * CURRENT_LOOP_ADC_SWITCH_THRESHOLD_RATIO)
    {
        Current_Sensor_UpdateAdcPair(v_abc.a, v_abc.b, v_abc.c);
    }

}

static uint16_t CurrentLoop_ReadAngleRawAvg(uint16_t samples, uint16_t delay_ms)
{
    uint32_t sum = 0U;
    if (samples == 0U)
    {
        return 0U;
    }

    for (uint16_t i = 0; i < samples; i++)
    {
        if (delay_ms > 0U)
        {
            HAL_Delay(delay_ms);
        }
        sum += TLE5012B_ReadAngleRaw();
    }
    return (uint16_t)(sum / samples);
}

static void CurrentLoop_CalibrateAdc(uint16_t offsets[CURRENT_SENSOR_ADC_CAL_GROUPS][2])
{
    uint16_t adc1 = 0U;
    uint16_t adc2 = 0U;

    if (offsets == NULL)
    {
        return;
    }

    for (uint8_t sel = 0; sel < CURRENT_SENSOR_ADC_CAL_GROUPS; sel++)
    {
        uint32_t sum1 = 0U;
        uint32_t sum2 = 0U;
        Current_Sensor_SetAdcSel(sel);

        if (g_calib_cfg.adc_delay_ms > 0U)
        {
            HAL_Delay(g_calib_cfg.adc_delay_ms);
        }

        for (uint16_t i = 0; i < g_calib_cfg.adc_samples; i++)
        {
            if (g_calib_cfg.adc_delay_ms > 0U)
            {
                HAL_Delay(g_calib_cfg.adc_delay_ms);
            }
            Current_Sensor_GetAdcRaw(&adc1, &adc2);
            sum1 += adc1;
            sum2 += adc2;
        }

        offsets[sel][0] = (uint16_t)(sum1 / g_calib_cfg.adc_samples);
        offsets[sel][1] = (uint16_t)(sum2 / g_calib_cfg.adc_samples);
    }
}

static void CurrentLoop_CalibrateAngle(uint16_t *offset, uint8_t *wire_swap)
{
    uint8_t swap = 0U;
    uint8_t pole_pairs = CURRENT_SENSOR_POLE_PAIRS;

    for (uint8_t attempt = 0U; attempt < 2U; attempt++)
    {
        uint8_t retry = 0U;
        uint16_t a90 = 0U;
        uint16_t a270 = 0U;
        uint16_t a_first = 0U;
        int32_t amount_f = 0;
        int32_t amount_r = 0;
        uint16_t pole_range = 0U;

        (void)attempt;
        g_motor_wire_swap = swap;
        Current_Sensor_SetMotorWireSwap(g_motor_wire_swap);

        for (uint8_t sub = 0; sub < 4U; sub++)
        {
            uint16_t angle_elec = (uint16_t)(sub * g_calib_cfg.angle_step_elec);
            CurrentLoop_ApplyVoltage(g_calib_cfg.voltage, 0.0f, angle_elec);
            HAL_Delay(g_calib_cfg.align_ms);

            uint16_t raw = CurrentLoop_ReadAngleRawAvg(g_calib_cfg.angle_samples,
                                                       g_calib_cfg.angle_delay_ms);
            if (sub == 1U)
            {
                a90 = raw;
            }
            else if (sub == 3U)
            {
                a270 = raw;
            }
        }

        int16_t delta_90_270 = (int16_t)(a270 - a90);
        if (delta_90_270 < 0 && swap == 0U)
        {
            swap = 1U;
            retry = 1U;
        }

        if (retry != 0U)
        {
            continue;
        }

        if (delta_90_270 != 0)
        {
            uint32_t detected = (uint32_t)(0x10000U / ((uint32_t)((uint16_t)delta_90_270) * 2U));
            if (detected >= 1U && detected <= 32U)
            {
                pole_pairs = (uint8_t)detected;
            }
        }
        pole_range = (uint16_t)(0x10000U / pole_pairs);
        a_first = a270;

        for (uint16_t pole = 0; pole < pole_pairs; pole++)
        {
            if (pole != 0U)
            {
                for (uint8_t sub = 0; sub < 4U; sub++)
                {
                    uint16_t angle_elec = (uint16_t)(sub * g_calib_cfg.angle_step_elec);
                    CurrentLoop_ApplyVoltage(g_calib_cfg.voltage, 0.0f, angle_elec);
                    HAL_Delay(g_calib_cfg.align_ms);

                    uint16_t raw = CurrentLoop_ReadAngleRawAvg(g_calib_cfg.angle_samples,
                                                               g_calib_cfg.angle_delay_ms);
                    if (sub == 3U)
                    {
                        a270 = raw;
                    }
                }
            }

            uint16_t a_shift = (uint16_t)(a270 - (uint16_t)(pole * pole_range));
            amount_f += (int16_t)(a_shift - a_first);
        }

        for (int32_t pole = (int32_t)pole_pairs - 1; pole >= 0; pole--)
        {
            for (int32_t sub = 3; sub >= 0; sub--)
            {
                uint16_t angle_elec = (uint16_t)((uint16_t)sub * g_calib_cfg.angle_step_elec);
                CurrentLoop_ApplyVoltage(g_calib_cfg.voltage, 0.0f, angle_elec);
                HAL_Delay(g_calib_cfg.align_ms);

                uint16_t raw = CurrentLoop_ReadAngleRawAvg(g_calib_cfg.angle_samples,
                                                           g_calib_cfg.angle_delay_ms);
                if (sub == 3)
                {
                    a270 = raw;
                }
            }

            uint16_t a_shift = (uint16_t)(a270 - (uint16_t)((uint32_t)pole * pole_range));
            amount_r += (int16_t)(a_shift - a_first);
        }

        if (offset != NULL)
        {
            int32_t bias = (int32_t)a_first +
                           (amount_f + amount_r) / (int32_t)pole_pairs / 2;
            uint32_t elec = (uint32_t)((uint16_t)bias) * pole_pairs;
            *offset = (uint16_t)(0U - (uint16_t)elec);
        }
        if (wire_swap != NULL)
        {
            *wire_swap = swap;
        }
        Current_Sensor_SetPolePairs(pole_pairs);
        return;
    }
}

static float CurrentLoop_ComputeDt(void)
{
    uint32_t period = Get_Auto_Reload_Registers();
    if (period == 0U)
    {
        period = 1U;
    }
    return (float)(period * 2U) / 170000000.0f;
}

void CurrentLoop_Init(void)
{
    DRV8323RS_WriteReg(0x06, 0x0283U | (7U << 2));

    CurrentLoop_LogReset();
    CurrentLoop_LogAppend("CALI START\n");
    CurrentLoop_LogAppend("CFG ADC%u/%u ALIGN%u ANG%u/%u V%u STEP0x%04X\n",
                          g_calib_cfg.adc_samples,
                          g_calib_cfg.adc_delay_ms,
                          g_calib_cfg.align_ms,
                          g_calib_cfg.angle_samples,
                          g_calib_cfg.angle_delay_ms,
                          (uint16_t)g_calib_cfg.voltage,
                          g_calib_cfg.angle_step_elec);

    g_loop_enabled = 0U;
    g_motor_wire_swap = 0U;

    uint32_t period = Get_Auto_Reload_Registers();
    uint32_t center = (period + 1U) / 2U;
    if (center == 0U)
    {
        center = 1U;
    }

    g_loop.pwm_center = (uint16_t)center;
    g_loop.pwm_limit = (uint16_t)((float)(center - 1U) * 0.92f * 1.15f);
    g_loop_mode = CURRENT_LOOP_DEFAULT_MODE;
    CurrentLoop_SetTargets(0.0f, 0.0f);
    PID_Init(&g_pid_d, 0.07f, 50.0f, 0.0f, -1600.0f, 1600.0f);
    PID_Init(&g_pid_q, 0.16f, 50.0f, 0.0f, -2165.0f, 2165.0f);
    SpeedLoop_Init();
    SpeedLoop_SetAccelRpmS(CURRENT_LOOP_DEFAULT_SPEED_ACCEL_RPM_S);
    SpeedLoop_SetIqLimit(CURRENT_LOOP_DEFAULT_SPEED_IQ_LIMIT);
    SpeedLoop_SetTargetRpm(0.0f);
    SpeedLoop_Enable(0U);
    SpeedLoop_Reset(TLE5012B_GetSpeedRpm(), 0.0f);
    g_last_v_abc.a = 0.0f;
    g_last_v_abc.b = 0.0f;
    g_last_v_abc.c = 0.0f;

    CurrentLoop_ApplyVoltage(0.0f, 0.0f, 0U);
    HAL_Delay(10U);

    uint16_t adc_offsets[CURRENT_SENSOR_ADC_CAL_GROUPS][2];
    CurrentLoop_CalibrateAdc(adc_offsets);
    Current_Sensor_SetAdcOffsets(adc_offsets);
    CurrentLoop_LogAppend("ADC0 %u %u\n", adc_offsets[0][0], adc_offsets[0][1]);
    CurrentLoop_LogAppend("ADC1 %u %u\n", adc_offsets[1][0], adc_offsets[1][1]);
    CurrentLoop_LogAppend("ADC2 %u %u\n", adc_offsets[2][0], adc_offsets[2][1]);

    uint16_t angle_offset = 0U;
    uint8_t wire_swap = 0U;
    CurrentLoop_CalibrateAngle(&angle_offset, &wire_swap);
    g_motor_wire_swap = wire_swap;
    Current_Sensor_SetMotorWireSwap(g_motor_wire_swap);
    Current_Sensor_SetAngleCalib(angle_offset);
    CurrentLoop_LogAppend("POLES %u\n", Current_Sensor_GetPolePairs());
    CurrentLoop_LogAppend("ANG_OFF %u CAL_SWAP %u APPLIED_SWAP %u\n",
                          angle_offset,
                          wire_swap,
                          g_motor_wire_swap);

    CurrentLoop_ApplyVoltage(0.0f, 0.0f, 0U);
#if CURRENT_LOOP_AUTO_START
    CurrentLoop_SetMode(CURRENT_LOOP_DEFAULT_MODE);
    if (CURRENT_LOOP_DEFAULT_MODE == CURRENT_LOOP_MODE_SPEED)
    {
        CurrentLoop_SetSpeedTargetRpm(CURRENT_LOOP_DEFAULT_DIR *
                                      CURRENT_LOOP_DEFAULT_SPEED_TARGET_RPM);
        CurrentLoop_LogAppend("RUN AUTO_START 1 MODE SPEED RPM %d\n",
                              (int)CURRENT_LOOP_DEFAULT_SPEED_TARGET_RPM);
    }
    else
    {
        CurrentLoop_SetTargets(0.0f, CURRENT_LOOP_DEFAULT_DIR * CURRENT_LOOP_DEFAULT_IQ_TARGET);
        CurrentLoop_LogAppend("RUN AUTO_START 1 MODE CURRENT IQ %d\n",
                              (int)CURRENT_LOOP_DEFAULT_IQ_TARGET);
    }
    g_loop_enabled = 1U;
#else
    CurrentLoop_SetMode(CURRENT_LOOP_MODE_CURRENT);
    CurrentLoop_SetTargets(0.0f, 0.0f);
    g_loop_enabled = 0U;
    CurrentLoop_LogAppend("RUN AUTO_START 0 IQ 0\n");
#endif

    DRV8323RS_WriteReg(0x06, 0x0283U);
    CurrentLoop_LogAppend("CALI DONE\n");
}

void CurrentLoop_SetMode(CurrentLoop_Mode mode)
{
    float measured_rpm = TLE5012B_GetSpeedRpm();

    if (mode == CURRENT_LOOP_MODE_SPEED)
    {
        g_loop_mode = CURRENT_LOOP_MODE_SPEED;
        SpeedLoop_Reset(measured_rpm, g_loop.iq_target);
        SpeedLoop_Enable(1U);
        g_loop.id_target = 0.0f;
        g_loop.iq_target = SpeedLoop_GetIqTarget();
        return;
    }

    SpeedLoop_Enable(0U);
    SpeedLoop_Reset(measured_rpm, g_loop.iq_cmd_target);
    g_loop_mode = CURRENT_LOOP_MODE_CURRENT;
    g_loop.id_target = g_loop.id_cmd_target;
    g_loop.iq_target = g_loop.iq_cmd_target;
}

CurrentLoop_Mode CurrentLoop_GetMode(void)
{
    return g_loop_mode;
}

void CurrentLoop_SetTargets(float id_target, float iq_target)
{
    g_loop.id_cmd_target = id_target;
    g_loop.iq_cmd_target = iq_target;
    if (g_loop_mode == CURRENT_LOOP_MODE_CURRENT)
    {
        g_loop.id_target = id_target;
        g_loop.iq_target = iq_target;
    }
}

void CurrentLoop_SetSpeedTargetRpm(float target_rpm)
{
    SpeedLoop_SetTargetRpm(target_rpm);
}

void CurrentLoop_SetSpeedAccelRpm(float accel_rpm_s)
{
    SpeedLoop_SetAccelRpmS(accel_rpm_s);
}

void CurrentLoop_SetSpeedIqLimit(float iq_limit)
{
    SpeedLoop_SetIqLimit(iq_limit);
}

void CurrentLoop_SetSpeedPid(float kp, float ki, float kd)
{
    SpeedLoop_SetPid(kp, ki, kd);
}

void CurrentLoop_GetSpeedPid(float *kp, float *ki, float *kd)
{
    SpeedLoop_State state;
    SpeedLoop_GetState(&state);

    if (kp != NULL)
    {
        *kp = state.kp;
    }
    if (ki != NULL)
    {
        *ki = state.ki;
    }
    if (kd != NULL)
    {
        *kd = state.kd;
    }
}

void CurrentLoop_GetSpeedInfo(float *target_rpm, float *measured_rpm, float *iq_target)
{
    SpeedLoop_State state;
    SpeedLoop_GetState(&state);

    if (target_rpm != NULL)
    {
        *target_rpm = state.target_rpm;
    }
    if (measured_rpm != NULL)
    {
        *measured_rpm = state.measured_rpm;
    }
    if (iq_target != NULL)
    {
        *iq_target = state.iq_target;
    }
}

void CurrentLoop_GetTuneState(CurrentLoop_TuneState *out)
{
    if (out == NULL)
    {
        return;
    }

    SpeedLoop_State speed_state;
    Current_Sensor_LoopState loop_state;

    SpeedLoop_GetState(&speed_state);
    Current_Sensor_GetLoopState(&loop_state);

    out->mode = g_loop_mode;
    out->speed_enabled = SpeedLoop_IsEnabled();
    out->fault_active = DRV8323RS_FaultActive() ? 1U : 0U;
    out->speed_kp = speed_state.kp;
    out->speed_ki = speed_state.ki;
    out->speed_kd = speed_state.kd;
    out->speed_iq_limit = speed_state.iq_limit;
    out->speed_target_rpm_cmd = speed_state.target_rpm_cmd;
    out->speed_target_rpm = speed_state.target_rpm;
    out->speed_accel_rpm_s = speed_state.accel_rpm_s;
    out->speed_measured_rpm = speed_state.measured_rpm;
    out->speed_iq_ref = speed_state.iq_target;
    out->id_target = g_loop.id_target;
    out->iq_target = g_loop.iq_target;
    out->id_meas = loop_state.id;
    out->iq_meas = loop_state.iq;
    out->bus_voltage = Current_Sensor_GetBusVoltage();
}

void CurrentLoop_Step(void)
{
    if (g_loop_enabled == 0U)
    {
        return;
    }

    Current_Sensor_LoopState loop;
    Current_Sensor_GetLoopState(&loop);
    float dt = CurrentLoop_ComputeDt();
    SpeedLoop_Step(dt);
    SpeedLoop_State speed_state;
    if (g_loop_mode == CURRENT_LOOP_MODE_SPEED)
    {
        g_loop.id_target = 0.0f;
        g_loop.iq_target = SpeedLoop_GetIqTarget();
    }
    else
    {
        g_loop.id_target = g_loop.id_cmd_target;
        g_loop.iq_target = g_loop.iq_cmd_target;
    }
    SpeedLoop_GetState(&speed_state);

    float angle = (float)loop.angle_elec * (6.2831853071795864769f / 65536.0f);
    float s = sinf(angle);
    float c = cosf(angle);
    float voltage_ratio = CurrentLoop_GetVoltageRatio();

    float v_d = PID_Compute(&g_pid_d, g_loop.id_target, loop.id, dt) / voltage_ratio;
    float v_q = PID_Compute(&g_pid_q, g_loop.iq_target, loop.iq, dt) / voltage_ratio;

    FOC_DQ v_dq = { .d = v_d, .q = v_q };
    FOC_AlphaBeta v_ab;
    FOC_InvPark(&v_dq, s, c, &v_ab);

    FOC_ABC v_abc;
    FOC_Svpwm(&v_ab, (float)g_loop.pwm_limit, &v_abc);
    CurrentLoop_ApplyDeadtimeComp(&v_abc, loop.ia, loop.ib, loop.ic);
    g_last_v_abc = v_abc;

    uint32_t period = Get_Auto_Reload_Registers();
    uint32_t duty_a = CurrentLoop_ClampDuty((int32_t)((float)g_loop.pwm_center - v_abc.a), period);
    uint32_t duty_b = CurrentLoop_ClampDuty((int32_t)((float)g_loop.pwm_center - v_abc.b), period);
    uint32_t duty_c = CurrentLoop_ClampDuty((int32_t)((float)g_loop.pwm_center - v_abc.c), period);

    if (g_motor_wire_swap != 0U)
    {
        uint32_t temp = duty_a;
        duty_a = duty_b;
        duty_b = temp;
    }

    PWM_SetDutyTicks(PWM_CH_A, duty_a);
    PWM_SetDutyTicks(PWM_CH_B, duty_b);
    PWM_SetDutyTicks(PWM_CH_C, duty_c);

    float v_norm = sqrtf(v_ab.alpha * v_ab.alpha + v_ab.beta * v_ab.beta);
    if (v_norm >= (float)g_loop.pwm_limit * CURRENT_LOOP_ADC_SWITCH_THRESHOLD_RATIO)
    {
        Current_Sensor_UpdateAdcPair(v_abc.a, v_abc.b, v_abc.c);
    }

    WaveTrace_PushCurrentLoopFromIsr(loop.angle_raw,
                                     loop.angle_elec,
                                     g_loop.id_target,
                                     g_loop.iq_target,
                                     loop.ia,
                                     loop.ib,
                                     loop.ic,
                                     speed_state.target_rpm,
                                     speed_state.measured_rpm,
                                     speed_state.iq_target,
                                     loop.id,
                                     loop.iq,
                                     v_abc.a,
                                     v_abc.b,
                                     v_abc.c);
}

void CurrentLoop_GetVabc(float *va, float *vb, float *vc)
{
    if (va != NULL)
    {
        *va = g_last_v_abc.a;
    }
    if (vb != NULL)
    {
        *vb = g_last_v_abc.b;
    }
    if (vc != NULL)
    {
        *vc = g_last_v_abc.c;
    }
}

size_t CurrentLoop_GetCalibLog(char *out, size_t max_len)
{
    if (out == NULL || max_len == 0U)
    {
        return 0U;
    }

    size_t copy_len = g_calib_log_len;
    if (copy_len >= max_len)
    {
        copy_len = max_len - 1U;
    }
    if (copy_len > 0U)
    {
        memcpy(out, g_calib_log, copy_len);
    }
    out[copy_len] = '\0';
    return copy_len;
}
