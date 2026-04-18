#include "PWM.h"

uint32_t Get_Auto_Reload_Registers(void)
{
  return __HAL_TIM_GET_AUTORELOAD(&htim1);
}

void PWM_Start(void)
{
  (void)HAL_TIM_PWM_Start(&htim1, PWM_CH_C);
  (void)HAL_TIM_PWM_Start(&htim1, PWM_CH_B);
  (void)HAL_TIM_PWM_Start(&htim1, PWM_CH_A);
}

void PWM_Stop(void)
{
  (void)HAL_TIM_PWM_Stop(&htim1, PWM_CH_C);
  (void)HAL_TIM_PWM_Stop(&htim1, PWM_CH_B);
  (void)HAL_TIM_PWM_Stop(&htim1, PWM_CH_A);
}

void PWM_SetDutyTicks(uint32_t channel, uint32_t ticks)
{
  uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim1);
  if (ticks > period)
  {
    ticks = period;
  }
  __HAL_TIM_SET_COMPARE(&htim1, channel, ticks);
}
