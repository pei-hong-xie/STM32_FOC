#ifndef PWM_H
#define PWM_H

#include "tim.h"
#include <stdint.h>

#define PWM_CH_C TIM_CHANNEL_1
#define PWM_CH_B TIM_CHANNEL_2
#define PWM_CH_A TIM_CHANNEL_3

#define DRV_PWM_HALF        2048

void PWM_Start(void);
void PWM_Stop(void);
void PWM_SetDutyTicks(uint32_t channel, uint32_t ticks);
uint32_t Get_Auto_Reload_Registers(void);

#endif /* PWM_H */
