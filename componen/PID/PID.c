#include "PID.h"

void PID_Init(PID_Handle *pid, float kp, float ki, float kd, float out_min, float out_max)
{
    if (pid == 0)
    {
        return;
    }
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0.0f;
    pid->prev_err = 0.0f;
    pid->out_min = out_min;
    pid->out_max = out_max;
}

float PID_Compute(PID_Handle *pid, float target, float measure, float dt)
{
    if (pid == 0)
    {
        return 0.0f;
    }

    float err = target - measure;
    float i_del = pid->ki * err * dt;

    float derivative = 0.0f;
    if (dt > 0.0f)
    {
        derivative = (err - pid->prev_err) / dt;
    }
    pid->prev_err = err;

    float out = pid->kp * err + pid->integral + pid->kd * derivative;
    if (out >= pid->out_max)
    {
        if (i_del < 0.0f)
        {
            pid->integral += i_del;
        }
    }
    else if (out <= pid->out_min)
    {
        if (i_del > 0.0f)
        {
            pid->integral += i_del;
        }
    }
    else
    {
        pid->integral += i_del;
        out += i_del;
    }
    if (pid->integral > pid->out_max)
    {
        pid->integral = pid->out_max;
    }
    else if (pid->integral < pid->out_min)
    {
        pid->integral = pid->out_min;
    }
    if (out > pid->out_max)
    {
        out = pid->out_max;
    }
    else if (out < pid->out_min)
    {
        out = pid->out_min;
    }
    return out;
}
