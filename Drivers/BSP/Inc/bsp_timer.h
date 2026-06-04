#ifndef BSP_TIMER_H
#define BSP_TIMER_H

#include "tim.h"

void BSP_TIM3_Init(void);
void BSP_TIM3_StartPWM(void);
void BSP_Servo_SetPulse(uint16_t pulse);
void BSP_Servo_SetAngle(uint16_t angle);

#endif /* BSP_TIMER_H */