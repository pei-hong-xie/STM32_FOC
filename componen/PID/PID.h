#ifndef PID_H
#define PID_H

typedef struct
{
    float kp;
    float ki;
    float kd;
    float integral;
    float prev_err;
    float out_min;
    float out_max;
} PID_Handle;

void PID_Init(PID_Handle *pid, float kp, float ki, float kd, float out_min, float out_max);
float PID_Compute(PID_Handle *pid, float target, float measure, float dt);

#endif /* PID_H */
