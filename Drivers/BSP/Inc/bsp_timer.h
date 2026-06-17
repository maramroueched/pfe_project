#ifndef BSP_TIMER_H
#define BSP_TIMER_H

#include <stdint.h>
#include "tim.h"

void     BSP_TIM3_Init(void);
void     BSP_TIM3_StartPWM(void);
void     BSP_Servo_SetPulse(uint16_t pulse);
void     BSP_Servo_SetAngle(uint16_t angle);

/** Retourne le temps écoulé depuis le démarrage en millisecondes (wrapper HAL_GetTick). */
uint32_t BSP_Timer_GetMs(void);

#endif /* BSP_TIMER_H */