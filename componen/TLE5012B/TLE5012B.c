#include "TLE5012B.h"

#include "spi.h"
#include "tim.h"

#define SEN_CNT 2U
#define TLE5012B_SPEED_WIN 5U

static uint16_t gpo_tx_val = SEN_CS_Pin;
static volatile uint16_t sen_rx_val[SEN_CNT] = {0};
static uint16_t sen_tx_val[SEN_CNT] = {0x8021, 0};
static uint16_t g_pos_rec[TLE5012B_SPEED_WIN];
static int32_t g_pos_tmp[TLE5012B_SPEED_WIN];
static int32_t g_speed_rec[TLE5012B_SPEED_WIN];
static uint16_t g_pos_avg;
static int32_t g_speed_cps;
static uint8_t g_speed_ready;
static volatile uint32_t g_dma_late_count;
static volatile uint16_t g_dma_late_used_raw;
static volatile uint16_t g_dma_late_observed_raw;

static uint32_t TLE5012B_GetLoopHz(void)
{
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim1);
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

void TLE5012B_Init(void)
{
    HAL_GPIO_WritePin(SEN_CS_GPIO_Port, SEN_CS_Pin, GPIO_PIN_SET);

    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, 300);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_5, 190);

#if TLE5012B_USE_DMA_SAMPLING
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
    __HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_CC4);
    __HAL_TIM_ENABLE_IT(&htim1, TIM_IT_CC4);

    HAL_DMA_Start(htim1.hdma[TIM_DMA_ID_CC4], (uint32_t)&gpo_tx_val,
                  (uint32_t)&SEN_CS_GPIO_Port->BRR, 1);
    __HAL_TIM_ENABLE_DMA(&htim1, TIM_DMA_CC4);

    SET_BIT(hspi1.Instance->CR2, SPI_CR2_RXDMAEN);
    SET_BIT(hspi1.Instance->CR2, SPI_CR2_TXDMAEN);
    TLE5012B_PrepareDma();
    __HAL_SPI_ENABLE(&hspi1);

    HAL_NVIC_SetPriority(TIM1_CC_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(TIM1_CC_IRQn);
#endif

    g_speed_ready = 0U;
    g_speed_cps = 0;
    g_pos_avg = 0U;
    g_dma_late_count = 0U;
    g_dma_late_used_raw = 0U;
    g_dma_late_observed_raw = 0U;
}

void TLE5012B_PrepareDma(void)
{
    __HAL_DMA_DISABLE(hspi1.hdmarx);
    hspi1.hdmarx->Instance->CNDTR = SEN_CNT;
    hspi1.hdmarx->Instance->CPAR = (uint32_t)&hspi1.Instance->DR;
    hspi1.hdmarx->Instance->CMAR = (uint32_t)sen_rx_val;
    __HAL_DMA_ENABLE(hspi1.hdmarx);

    __HAL_DMA_DISABLE(hspi1.hdmatx);
    hspi1.hdmatx->Instance->CNDTR = SEN_CNT;
    hspi1.hdmatx->Instance->CPAR = (uint32_t)&hspi1.Instance->DR;
    hspi1.hdmatx->Instance->CMAR = (uint32_t)sen_tx_val;
}

uint16_t TLE5012B_ReadReg(uint8_t addr)
{
    uint16_t buf[2];
    buf[0] = 0x8001U | ((uint16_t)addr << 4);

    HAL_GPIO_WritePin(SEN_CS_GPIO_Port, SEN_CS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t *)buf, 1, HAL_MAX_DELAY);
    HAL_SPI_Receive(&hspi1, (uint8_t *)buf, 1, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(SEN_CS_GPIO_Port, SEN_CS_Pin, GPIO_PIN_SET);

    return buf[0];
}

void TLE5012B_WriteReg(uint8_t addr, uint16_t value)
{
    uint16_t buf[2];
    buf[0] = 0x0001U | ((uint16_t)addr << 4);
    buf[1] = value;

    HAL_GPIO_WritePin(SEN_CS_GPIO_Port, SEN_CS_Pin, GPIO_PIN_RESET);
    HAL_SPI_Transmit(&hspi1, (uint8_t *)buf, 2, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(SEN_CS_GPIO_Port, SEN_CS_Pin, GPIO_PIN_SET);
}

uint16_t TLE5012B_ReadAngleRaw(void)
{
    uint16_t raw = (uint16_t)(sen_rx_val[1] << 1);
    return (uint16_t)(0xFFFFU - raw);
}

uint16_t TLE5012B_ReadAngleRawBlocking(void)
{
    uint16_t raw = (uint16_t)(TLE5012B_ReadReg(0x02U) << 1);
    return (uint16_t)(0xFFFFU - raw);
}

void TLE5012B_RecordDmaLate(uint16_t used_raw, uint16_t observed_raw)
{
    g_dma_late_count++;
    g_dma_late_used_raw = used_raw;
    g_dma_late_observed_raw = observed_raw;
}

void TLE5012B_UpdateSpeed(uint16_t angle_raw)
{
    if (g_speed_ready == 0U)
    {
        for (uint32_t i = 0; i < TLE5012B_SPEED_WIN; i++)
        {
            g_pos_rec[i] = angle_raw;
            g_speed_rec[i] = 0;
        }
        g_pos_avg = angle_raw;
        g_speed_cps = 0;
        g_speed_ready = 1U;
        return;
    }

    for (uint32_t i = 0; i + 1U < TLE5012B_SPEED_WIN; i++)
    {
        g_pos_rec[i] = g_pos_rec[i + 1U];
    }
    g_pos_rec[TLE5012B_SPEED_WIN - 1U] = angle_raw;

    g_pos_tmp[0] = g_pos_rec[0];
    for (uint32_t i = 0; i + 1U < TLE5012B_SPEED_WIN; i++)
    {
        int16_t delta = (int16_t)(g_pos_rec[i + 1U] - g_pos_rec[0]);
        g_pos_tmp[i + 1U] = g_pos_tmp[0] + delta;
    }

    int32_t pos_sum = 0;
    int32_t pos_min = g_pos_tmp[0];
    int32_t pos_max = g_pos_tmp[0];
    for (uint32_t i = 0; i < TLE5012B_SPEED_WIN; i++)
    {
        pos_sum += g_pos_tmp[i];
        if (g_pos_tmp[i] < pos_min)
        {
            pos_min = g_pos_tmp[i];
        }
        if (g_pos_tmp[i] > pos_max)
        {
            pos_max = g_pos_tmp[i];
        }
    }

    uint16_t pos_avg = (uint16_t)((pos_sum - pos_min - pos_max) / 3);
    int16_t pos_delta = (int16_t)(pos_avg - g_pos_avg);
    g_pos_avg = pos_avg;

    int32_t speed = (int32_t)pos_delta * (int32_t)TLE5012B_GetLoopHz();
    for (uint32_t i = 0; i + 1U < TLE5012B_SPEED_WIN; i++)
    {
        g_speed_rec[i] = g_speed_rec[i + 1U];
    }
    g_speed_rec[TLE5012B_SPEED_WIN - 1U] = speed;

    int64_t speed_sum = 0;
    for (uint32_t i = 0; i < TLE5012B_SPEED_WIN; i++)
    {
        speed_sum += g_speed_rec[i];
    }
    g_speed_cps = (int32_t)(speed_sum / (int64_t)TLE5012B_SPEED_WIN);
}

uint16_t TLE5012B_GetAngleFiltered(void)
{
    return g_pos_avg;
}

int32_t TLE5012B_GetSpeed(void)
{
    return g_speed_cps;
}

float TLE5012B_GetSpeedRpm(void)
{
    return (float)g_speed_cps * (60.0f / 65536.0f);
}

uint32_t TLE5012B_GetDmaLateCount(void)
{
    return g_dma_late_count;
}

uint16_t TLE5012B_GetDmaLateUsedRaw(void)
{
    return g_dma_late_used_raw;
}

uint16_t TLE5012B_GetDmaLateObservedRaw(void)
{
    return g_dma_late_observed_raw;
}

void TIM1_CC_IRQHandler(void)
{
    __HAL_DMA_ENABLE(hspi1.hdmatx);
    __HAL_TIM_CLEAR_FLAG(&htim1, TIM_FLAG_CC4);
}
