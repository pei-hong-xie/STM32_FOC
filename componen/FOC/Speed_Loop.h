#ifndef SPEED_LOOP_H
#define SPEED_LOOP_H

#include <stdint.h>

#define SPEED_LOOP_DEFAULT_KP             0.12f
#define SPEED_LOOP_DEFAULT_KI             2.0f
#define SPEED_LOOP_DEFAULT_KD             0.0f
#define SPEED_LOOP_DEFAULT_UPDATE_DIVIDER 5U
#define SPEED_LOOP_DEFAULT_ACCEL_RPM_S    1200.0f
#define SPEED_LOOP_DEFAULT_IQ_LIMIT       3000.0f

typedef struct
{
    float target_rpm_cmd;
    float target_rpm;
    float measured_rpm;
    float iq_target;
    float accel_rpm_s;
    float iq_limit;
    float kp;
    float ki;
    float kd;
    uint8_t enabled;
    uint8_t update_divider;
    uint8_t update_counter;
} SpeedLoop_State;

void SpeedLoop_Init(void);
void SpeedLoop_Reset(float measured_rpm, float iq_seed);
void SpeedLoop_Enable(uint8_t enable);
uint8_t SpeedLoop_IsEnabled(void);
void SpeedLoop_SetTargetRpm(float target_rpm);
void SpeedLoop_SetAccelRpmS(float accel_rpm_s);
void SpeedLoop_SetIqLimit(float iq_limit);
void SpeedLoop_SetUpdateDivider(uint8_t divider);
void SpeedLoop_SetPid(float kp, float ki, float kd);
void SpeedLoop_Step(float current_loop_dt_s);
float SpeedLoop_GetIqTarget(void);
void SpeedLoop_GetState(SpeedLoop_State *out);

#endif /* SPEED_LOOP_H */
