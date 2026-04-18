#ifndef CURRENT_SENSOR_H
#define CURRENT_SENSOR_H

#include <stdint.h>

#define CURRENT_SENSOR_POLE_PAIRS 7U
#define CURRENT_SENSOR_ADC_CAL_GROUPS 3U
#define CURRENT_SENSOR_ADC_REG_INTERVAL 64U
#define CURRENT_SENSOR_ADC_REF_VOLTAGE 3.3f
#define CURRENT_SENSOR_ADC_MAX_COUNT 4095.0f
#define CURRENT_SENSOR_BUS_DIVIDER_UP_OHM 75000.0f
#define CURRENT_SENSOR_BUS_DIVIDER_DOWN_OHM 4700.0f
#define CURRENT_SENSOR_BUS_VOLTAGE_NOMINAL 24.0f
#define CURRENT_SENSOR_BUS_VOLTAGE_FILTER_ALPHA 0.05f

typedef struct
{
    uint16_t adc1_raw;
    uint16_t adc2_raw;
    uint16_t angle_raw;
    uint16_t angle_elec;
    int16_t ia;
    int16_t ib;
    int16_t ic;
    float id;
    float iq;
    float vd;
    float vq;
    uint32_t duty_a;
    uint32_t duty_b;
    uint32_t duty_c;
} Current_Sensor_LoopState;

typedef enum
{
    CURRENT_SENSOR_STAGE_ADC_CAL = 0,
    CURRENT_SENSOR_STAGE_RUN
} Current_Sensor_Stage;

typedef struct
{
    uint8_t done;
    uint16_t target;
    uint16_t count;
    uint32_t sum1;
    uint32_t sum2;
} Current_Sensor_AdcCalib;

void Current_Sensor_Init(void);
void Current_Sensor_AdcIsr(void);
uint16_t Current_Sensor_GetAdc1Offset(void);
uint16_t Current_Sensor_GetAdc2Offset(void);
uint8_t Current_Sensor_IsCalibrated(void);
uint8_t Current_Sensor_PopAdcCalibLog(uint16_t *off1, uint16_t *off2);
void Current_Sensor_GetAdcRaw(uint16_t *adc1, uint16_t *adc2);
uint16_t Current_Sensor_GetBusAdcRaw(void);
float Current_Sensor_GetBusVoltage(void);
float Current_Sensor_GetBusVoltageNominal(void);
void Current_Sensor_GetPhaseCurrent(int16_t *ia, int16_t *ib, int16_t *ic);
void Current_Sensor_GetDQCurrent(float *id, float *iq);
void Current_Sensor_UpdateAdcPair(float v_a, float v_b, float v_c);
uint16_t Current_Sensor_GetAngleElec(void);
void Current_Sensor_GetLoopState(Current_Sensor_LoopState *out);
void Current_Sensor_SetAdcOffset(uint16_t off1, uint16_t off2);
void Current_Sensor_SetAdcOffsets(uint16_t offsets[CURRENT_SENSOR_ADC_CAL_GROUPS][2]);
void Current_Sensor_SetAdcSel(uint8_t sel);
void Current_Sensor_SetAngleCalib(uint16_t offset);
void Current_Sensor_SetMotorWireSwap(uint8_t swap);
void Current_Sensor_SetPolePairs(uint8_t pole_pairs);
uint8_t Current_Sensor_GetPolePairs(void);

#endif /* CURRENT_SENSOR_H */
