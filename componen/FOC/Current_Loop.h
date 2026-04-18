#ifndef CURRENT_LOOP_H
#define CURRENT_LOOP_H

#include <stddef.h>
#include <stdint.h>
#include "../PID/PID.h"
#include "../PWM/PWM.h"
#include "../Current_Sensor/Current_Sensor.h"
#include "FOC.H"

typedef enum
{
    CURRENT_LOOP_MODE_CURRENT = 0U,
    CURRENT_LOOP_MODE_SPEED = 1U
} CurrentLoop_Mode;

typedef struct
{
    float id_target;
    float iq_target;
    float id_cmd_target;
    float iq_cmd_target;
    uint16_t pwm_center;
    uint16_t pwm_limit;
} CurrentLoop_State;

typedef struct
{
    uint16_t adc_samples;
    uint16_t adc_delay_ms;
    uint16_t align_ms;
    uint16_t angle_samples;
    uint16_t angle_delay_ms;
    float voltage;
    uint16_t angle_step_elec;
} CurrentLoop_CalibConfig;

typedef struct
{
    CurrentLoop_Mode mode;
    uint8_t speed_enabled;
    uint8_t fault_active;
    float speed_kp;
    float speed_ki;
    float speed_kd;
    float speed_iq_limit;
    float speed_target_rpm_cmd;
    float speed_target_rpm;
    float speed_accel_rpm_s;
    float speed_measured_rpm;
    float speed_iq_ref;
    float id_target;
    float iq_target;
    float id_meas;
    float iq_meas;
    float bus_voltage;
} CurrentLoop_TuneState;

#define CURRENT_LOOP_DIR_FORWARD (1.0f)
#define CURRENT_LOOP_DIR_REVERSE (-1.0f)
#define CURRENT_LOOP_AUTO_START 1U
#define CURRENT_LOOP_DEFAULT_MODE CURRENT_LOOP_MODE_SPEED
#define CURRENT_LOOP_DEFAULT_DIR CURRENT_LOOP_DIR_FORWARD
#define CURRENT_LOOP_DEFAULT_IQ_TARGET 300.0f
#define CURRENT_LOOP_DEFAULT_SPEED_TARGET_RPM 1200.0f
#define CURRENT_LOOP_DEFAULT_SPEED_ACCEL_RPM_S 1200.0f
#define CURRENT_LOOP_DEFAULT_SPEED_IQ_LIMIT 3000.0f

void CurrentLoop_Init(void);
void CurrentLoop_SetMode(CurrentLoop_Mode mode);
CurrentLoop_Mode CurrentLoop_GetMode(void);
void CurrentLoop_SetTargets(float id_target, float iq_target);
void CurrentLoop_SetSpeedTargetRpm(float target_rpm);
void CurrentLoop_SetSpeedAccelRpm(float accel_rpm_s);
void CurrentLoop_SetSpeedIqLimit(float iq_limit);
void CurrentLoop_SetSpeedPid(float kp, float ki, float kd);
void CurrentLoop_GetSpeedPid(float *kp, float *ki, float *kd);
void CurrentLoop_GetSpeedInfo(float *target_rpm, float *measured_rpm, float *iq_target);
void CurrentLoop_GetTuneState(CurrentLoop_TuneState *out);
void CurrentLoop_Step(void);
void CurrentLoop_GetVabc(float *va, float *vb, float *vc);
size_t CurrentLoop_GetCalibLog(char *out, size_t max_len);

#endif /* CURRENT_LOOP_H */
