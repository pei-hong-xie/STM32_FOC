#include "Current_Sensor.h"

#include "adc.h"
#include <math.h>
#include <string.h>
#include "../FOC/FOC.h"
#include "../FOC/Current_Loop.h"
#include "../TLE5012B/TLE5012B.h"

static Current_Sensor_Stage g_stage = CURRENT_SENSOR_STAGE_ADC_CAL;
static uint16_t g_adc_offset[CURRENT_SENSOR_ADC_CAL_GROUPS][2];
static uint8_t g_adc_sel;
static volatile uint8_t g_adc_log_ready;
static volatile Current_Sensor_LoopState g_loop;
static uint16_t g_angle_offset;
static uint8_t g_motor_wire_swap;
static uint8_t g_pole_pairs = CURRENT_SENSOR_POLE_PAIRS;
static uint16_t g_adc_dc_raw;
static uint32_t g_adc_reg_count;
static float g_bus_voltage;
static float g_bus_voltage_nominal = CURRENT_SENSOR_BUS_VOLTAGE_NOMINAL;

static uint32_t Current_Sensor_GetLoopHz(void)
{
    uint32_t period = Get_Auto_Reload_Registers();
    if (period == 0U)
    {
        period = 1U;
    }
    period *= 2U;
    if (period == 0U)
    {
        period = 1U;
    }
    return 170000000U / period;
}

static void Current_Sensor_UpdateBusVoltage(void)
{
    if ((g_adc_reg_count++ & (CURRENT_SENSOR_ADC_REG_INTERVAL - 1U)) != 0U)
    {
        return;
    }

    if (LL_ADC_REG_IsConversionOngoing(hadc1.Instance) == 0U)
    {
        (void)HAL_ADC_GetValue(&hadc1);
        g_adc_dc_raw = (uint16_t)HAL_ADC_GetValue(&hadc2);
        LL_ADC_REG_StartConversion(hadc1.Instance);

        float v_adc = ((float)g_adc_dc_raw * CURRENT_SENSOR_ADC_REF_VOLTAGE) /
                      CURRENT_SENSOR_ADC_MAX_COUNT;
        float divider = (CURRENT_SENSOR_BUS_DIVIDER_UP_OHM + CURRENT_SENSOR_BUS_DIVIDER_DOWN_OHM) /
                        CURRENT_SENSOR_BUS_DIVIDER_DOWN_OHM;
        float v_bus = v_adc * divider;
        g_bus_voltage += (v_bus - g_bus_voltage) * CURRENT_SENSOR_BUS_VOLTAGE_FILTER_ALPHA;
    }
}

static void Current_Sensor_SetInjectedChannel(ADC_TypeDef *adc, uint32_t channel)
{
    adc->JSQR = (adc->JSQR & 0x1FFU) | (channel << 9);
}

static void Current_Sensor_UpdateAdcChannels(uint8_t sel)
{
    if (sel == 0U)
    {
        Current_Sensor_SetInjectedChannel(hadc1.Instance, 1U);
        Current_Sensor_SetInjectedChannel(hadc2.Instance, 2U);
    }
    else if (sel == 1U)
    {
        Current_Sensor_SetInjectedChannel(hadc1.Instance, 3U);
        Current_Sensor_SetInjectedChannel(hadc2.Instance, 1U);
    }
    else
    {
        Current_Sensor_SetInjectedChannel(hadc1.Instance, 3U);
        Current_Sensor_SetInjectedChannel(hadc2.Instance, 2U);
    }
}

void Current_Sensor_Init(void)
{
    memset((void *)&g_loop, 0, sizeof(g_loop));
    g_stage = CURRENT_SENSOR_STAGE_ADC_CAL;
    g_angle_offset = 0U;
    g_motor_wire_swap = 0U;
    g_pole_pairs = CURRENT_SENSOR_POLE_PAIRS;
    g_adc_dc_raw = 0U;
    g_adc_reg_count = 0U;
    g_bus_voltage = g_bus_voltage_nominal;

    LL_ADC_SetChannelSamplingTime(hadc1.Instance, LL_ADC_CHANNEL_1, LL_ADC_SAMPLINGTIME_24CYCLES_5);
    LL_ADC_SetChannelSamplingTime(hadc1.Instance, LL_ADC_CHANNEL_2, LL_ADC_SAMPLINGTIME_24CYCLES_5);
    LL_ADC_SetChannelSamplingTime(hadc1.Instance, LL_ADC_CHANNEL_3, LL_ADC_SAMPLINGTIME_24CYCLES_5);
    LL_ADC_SetChannelSamplingTime(hadc2.Instance, LL_ADC_CHANNEL_1, LL_ADC_SAMPLINGTIME_24CYCLES_5);
    LL_ADC_SetChannelSamplingTime(hadc2.Instance, LL_ADC_CHANNEL_2, LL_ADC_SAMPLINGTIME_24CYCLES_5);

    HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
    HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
    HAL_ADC_Start(&hadc1);
    HAL_ADC_Start(&hadc2);
    HAL_ADCEx_InjectedStart_IT(&hadc2);
    HAL_ADCEx_InjectedStart_IT(&hadc1);

    for (uint8_t i = 0; i < CURRENT_SENSOR_ADC_CAL_GROUPS; i++)
    {
        g_adc_offset[i][0] = 0U;
        g_adc_offset[i][1] = 0U;
    }
    g_adc_sel = 0U;
    Current_Sensor_UpdateAdcChannels(g_adc_sel);
    g_adc_log_ready = 0U;

    HAL_NVIC_SetPriority(ADC1_2_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(ADC1_2_IRQn);
}

static void Current_Sensor_CurrentLoopStep(uint16_t adc1_raw, uint16_t adc2_raw)
{
    int16_t i_a = 0;
    int16_t i_b = 0;
    int16_t i_c = 0;

    if (g_motor_wire_swap != 0U)
    {
        uint16_t temp = adc1_raw;
        adc1_raw = adc2_raw;
        adc2_raw = temp;
    }

    if (g_adc_sel == 0U)
    {
        i_a = (int16_t)(adc1_raw - g_adc_offset[0][0]);
        i_b = (int16_t)(adc2_raw - g_adc_offset[0][1]);
        i_c = (int16_t)(-i_a - i_b);
    }
    else if (g_adc_sel == 1U)
    {
        i_c = (int16_t)(adc1_raw - g_adc_offset[1][0]);
        i_a = (int16_t)(adc2_raw - g_adc_offset[1][1]);
        i_b = (int16_t)(-i_a - i_c);
    }
    else
    {
        i_c = (int16_t)(adc1_raw - g_adc_offset[2][0]);
        i_b = (int16_t)(adc2_raw - g_adc_offset[2][1]);
        i_a = (int16_t)(-i_b - i_c);
    }

    g_loop.ia = i_a;
    g_loop.ib = i_b;
    g_loop.ic = i_c;

    float angle = (float)g_loop.angle_elec * (6.2831853071795864769f / 65536.0f);
    float s = sinf(angle);
    float c = cosf(angle);

    FOC_AlphaBeta i_ab;
    FOC_DQ i_dq;
    FOC_Clarke((float)i_a, (float)i_b, &i_ab);
    FOC_Park(&i_ab, s, c, &i_dq);
    g_loop.id = i_dq.d;
    g_loop.iq = i_dq.q;
}

void Current_Sensor_AdcIsr(void)
{
    uint16_t adc1 = (uint16_t)HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);
    uint16_t adc2 = (uint16_t)HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_1);
    g_loop.adc1_raw = adc1;
    g_loop.adc2_raw = adc2;
    Current_Sensor_UpdateBusVoltage();

    uint16_t angle_raw;
#if TLE5012B_USE_DMA_SAMPLING
    angle_raw = TLE5012B_ReadAngleRaw();
#else
    angle_raw = TLE5012B_ReadAngleRawBlocking();
#endif
    g_loop.angle_raw = angle_raw;

    TLE5012B_UpdateSpeed(angle_raw);
    uint16_t angle_filt = TLE5012B_GetAngleFiltered();
    float speed_cps = (float)TLE5012B_GetSpeed();
    float comp = speed_cps * (2.0f / (float)Current_Sensor_GetLoopHz() + 0.000019f);
    uint16_t angle_mech = (uint16_t)((int32_t)angle_filt + (int32_t)lroundf(comp));

    uint32_t pole_pairs = g_pole_pairs;
    if (pole_pairs == 0U)
    {
        pole_pairs = 1U;
    }

    g_loop.angle_elec = (uint16_t)((((uint32_t)angle_mech * pole_pairs) +
                                    g_angle_offset) & 0xFFFFU);
    Current_Sensor_CurrentLoopStep(adc1, adc2);
    CurrentLoop_Step();

#if TLE5012B_USE_DMA_SAMPLING
    uint16_t enc_check = TLE5012B_ReadAngleRaw();
    if (enc_check != angle_raw)
    {
        TLE5012B_RecordDmaLate(angle_raw, enc_check);
    }
    HAL_GPIO_WritePin(SEN_CS_GPIO_Port, SEN_CS_Pin, GPIO_PIN_SET);
    TLE5012B_PrepareDma();
#endif
}

uint16_t Current_Sensor_GetAdc1Offset(void)
{
    return g_adc_offset[0][0];
}

uint16_t Current_Sensor_GetAdc2Offset(void)
{
    return g_adc_offset[0][1];
}

uint8_t Current_Sensor_IsCalibrated(void)
{
    return (g_stage == CURRENT_SENSOR_STAGE_RUN);
}

uint8_t Current_Sensor_PopAdcCalibLog(uint16_t *off1, uint16_t *off2)
{
    if (g_adc_log_ready == 0U)
    {
        return 0U;
    }

    *off1 = g_adc_offset[0][0];
    *off2 = g_adc_offset[0][1];
    g_adc_log_ready = 0U;
    return 1U;
}

void ADC1_2_IRQHandler(void)
{
    Current_Sensor_AdcIsr();
}

void Current_Sensor_GetAdcRaw(uint16_t *adc1, uint16_t *adc2)
{
    if (adc1 != NULL)
    {
        *adc1 = g_loop.adc1_raw;
    }
    if (adc2 != NULL)
    {
        *adc2 = g_loop.adc2_raw;
    }
}

uint16_t Current_Sensor_GetBusAdcRaw(void)
{
    return g_adc_dc_raw;
}

float Current_Sensor_GetBusVoltage(void)
{
    return g_bus_voltage;
}

float Current_Sensor_GetBusVoltageNominal(void)
{
    return g_bus_voltage_nominal;
}

void Current_Sensor_GetPhaseCurrent(int16_t *ia, int16_t *ib, int16_t *ic)
{
    if (ia != NULL)
    {
        *ia = g_loop.ia;
    }
    if (ib != NULL)
    {
        *ib = g_loop.ib;
    }
    if (ic != NULL)
    {
        *ic = g_loop.ic;
    }
}

void Current_Sensor_GetDQCurrent(float *id, float *iq)
{
    if (id != NULL)
    {
        *id = g_loop.id;
    }
    if (iq != NULL)
    {
        *iq = g_loop.iq;
    }
}

void Current_Sensor_UpdateAdcPair(float v_a, float v_b, float v_c)
{
    if (v_c >= v_a && v_c >= v_b)
    {
        g_adc_sel = 0U;
    }
    else if (v_b >= v_a && v_b >= v_c)
    {
        g_adc_sel = 1U;
    }
    else
    {
        g_adc_sel = 2U;
    }

    Current_Sensor_UpdateAdcChannels(g_adc_sel);
}

uint16_t Current_Sensor_GetAngleElec(void)
{
    return g_loop.angle_elec;
}

void Current_Sensor_GetLoopState(Current_Sensor_LoopState *out)
{
    if (out != NULL)
    {
        *out = g_loop;
    }
}

void Current_Sensor_SetAdcOffset(uint16_t off1, uint16_t off2)
{
    uint16_t offsets[CURRENT_SENSOR_ADC_CAL_GROUPS][2];
    for (uint8_t i = 0; i < CURRENT_SENSOR_ADC_CAL_GROUPS; i++)
    {
        offsets[i][0] = off1;
        offsets[i][1] = off2;
    }
    Current_Sensor_SetAdcOffsets(offsets);
}

void Current_Sensor_SetAdcOffsets(uint16_t offsets[CURRENT_SENSOR_ADC_CAL_GROUPS][2])
{
    if (offsets == NULL)
    {
        return;
    }

    for (uint8_t i = 0; i < CURRENT_SENSOR_ADC_CAL_GROUPS; i++)
    {
        g_adc_offset[i][0] = offsets[i][0];
        g_adc_offset[i][1] = offsets[i][1];
    }
    g_stage = CURRENT_SENSOR_STAGE_RUN;
    g_adc_log_ready = 1U;
}

void Current_Sensor_SetAdcSel(uint8_t sel)
{
    if (sel >= CURRENT_SENSOR_ADC_CAL_GROUPS)
    {
        sel = 0U;
    }
    g_adc_sel = sel;
    Current_Sensor_UpdateAdcChannels(g_adc_sel);
}

void Current_Sensor_SetAngleCalib(uint16_t offset)
{
    g_angle_offset = offset;
}

void Current_Sensor_SetMotorWireSwap(uint8_t swap)
{
    g_motor_wire_swap = (swap != 0U) ? 1U : 0U;
}

void Current_Sensor_SetPolePairs(uint8_t pole_pairs)
{
    g_pole_pairs = (pole_pairs == 0U) ? 1U : pole_pairs;
}

uint8_t Current_Sensor_GetPolePairs(void)
{
    return g_pole_pairs;
}
