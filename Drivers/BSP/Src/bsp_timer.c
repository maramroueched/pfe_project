#include "bsp_timer.h"

void BSP_TIM3_Init(void)
{
    MX_TIM3_Init();
}

void BSP_TIM3_StartPWM(void)
{
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
}

void BSP_Servo_SetPulse(uint16_t pulse)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
}

void BSP_Servo_SetAngle(uint16_t angle)
{
    uint16_t pulse;

    if (angle > 180U) {
        angle = 180U;
    }

    pulse = 1000U + ((angle * 1000U) / 180U);
    BSP_Servo_SetPulse(pulse);
}

uint32_t BSP_Timer_GetMs(void)
{
    return HAL_GetTick();
}