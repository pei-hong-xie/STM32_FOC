#include "Speed_Loop.h"

#include <math.h>
#include <string.h>

#include "../PID/PID.h"
#include "../TLE5012B/TLE5012B.h"

static PID_Handle g_pid_speed;
static SpeedLoop_State g_speed_loop;

static float SpeedLoop_Clamp(float value, float limit_abs)
{
    if (value > limit_abs)
    {
        return limit_abs;
    }
    if (value < -limit_abs)
    {
        return -limit_abs;
    }
    return value;
}

static void SpeedLoop_ResetPid(float iq_seed)
{
    PID_Init(&g_pid_speed,
             g_speed_loop.kp,
             g_speed_loop.ki,
             g_speed_loop.kd,
             -g_speed_loop.iq_limit,
             g_speed_loop.iq_limit);
    g_pid_speed.integral = SpeedLoop_Clamp(iq_seed, g_speed_loop.iq_limit);
    g_speed_loop.iq_target = g_pid_speed.integral;
}

void SpeedLoop_Init(void)
{
    memset(&g_speed_loop, 0, sizeof(g_speed_loop));
    g_speed_loop.accel_rpm_s = SPEED_LOOP_DEFAULT_ACCEL_RPM_S;
    g_speed_loop.iq_limit = SPEED_LOOP_DEFAULT_IQ_LIMIT;
    g_speed_loop.kp = SPEED_LOOP_DEFAULT_KP;
    g_speed_loop.ki = SPEED_LOOP_DEFAULT_KI;
    g_speed_loop.kd = SPEED_LOOP_DEFAULT_KD;
    g_speed_loop.update_divider = SPEED_LOOP_DEFAULT_UPDATE_DIVIDER;
    SpeedLoop_ResetPid(0.0f);
}

void SpeedLoop_Reset(float measured_rpm, float iq_seed)
{
    g_speed_loop.target_rpm_cmd = measured_rpm;
    g_speed_loop.target_rpm = measured_rpm;
    g_speed_loop.measured_rpm = measured_rpm;
    g_speed_loop.update_counter = 0U;
    SpeedLoop_ResetPid(iq_seed);
}

void SpeedLoop_Enable(uint8_t enable)
{
    g_speed_loop.enabled = (enable != 0U) ? 1U : 0U;
    g_speed_loop.update_counter = 0U;
}

uint8_t SpeedLoop_IsEnabled(void)
{
    return g_speed_loop.enabled;
}

void SpeedLoop_SetTargetRpm(float target_rpm)
{
    g_speed_loop.target_rpm_cmd = target_rpm;
}

void SpeedLoop_SetAccelRpmS(float accel_rpm_s)
{
    if (accel_rpm_s < 0.0f)
    {
        accel_rpm_s = -accel_rpm_s;
    }
    g_speed_loop.accel_rpm_s = accel_rpm_s;
}

void SpeedLoop_SetIqLimit(float iq_limit)
{
    if (iq_limit < 1.0f)
    {
        iq_limit = 1.0f;
    }
    if (iq_limit < 0.0f)
    {
        iq_limit = -iq_limit;
    }
    g_speed_loop.iq_limit = iq_limit;
    SpeedLoop_ResetPid(g_speed_loop.iq_target);
}

void SpeedLoop_SetUpdateDivider(uint8_t divider)
{
    g_speed_loop.update_divider = (divider == 0U) ? 1U : divider;
}

void SpeedLoop_SetPid(float kp, float ki, float kd)
{
    g_speed_loop.kp = kp;
    g_speed_loop.ki = ki;
    g_speed_loop.kd = kd;
    SpeedLoop_ResetPid(g_speed_loop.iq_target);
}

void SpeedLoop_Step(float current_loop_dt_s)
{
    g_speed_loop.measured_rpm = TLE5012B_GetSpeedRpm();

    if (g_speed_loop.enabled == 0U)
    {
        return;
    }

    g_speed_loop.update_counter++;
    if (g_speed_loop.update_counter < g_speed_loop.update_divider)
    {
        return;
    }
    g_speed_loop.update_counter = 0U;

    float dt = current_loop_dt_s * (float)g_speed_loop.update_divider;
    if (dt <= 0.0f)
    {
        return;
    }

    float max_step = g_speed_loop.accel_rpm_s * dt;
    float delta = g_speed_loop.target_rpm_cmd - g_speed_loop.target_rpm;
    if (delta > max_step)
    {
        delta = max_step;
    }
    else if (delta < -max_step)
    {
        delta = -max_step;
    }
    g_speed_loop.target_rpm += delta;

    g_speed_loop.iq_target = PID_Compute(&g_pid_speed,
                                         g_speed_loop.target_rpm,
                                         g_speed_loop.measured_rpm,
                                         dt);
}

float SpeedLoop_GetIqTarget(void)
{
    return g_speed_loop.iq_target;
}

void SpeedLoop_GetState(SpeedLoop_State *out)
{
    if (out == NULL)
    {
        return;
    }
    *out = g_speed_loop;
}
