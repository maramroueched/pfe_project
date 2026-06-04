/**
  ******************************************************************************
  * @file           : rain_wiper.c
  * @brief          : Rain Wiper (Servo) Driver Implementation
  *                   Hardware access via BSP only — HAL NOT used directly.
  ******************************************************************************
  */

#include "rain_wiper.h"
/* bsp_timer.h already pulled in through rain_wiper.h */

static uint16_t            current_angle         = 90U;
static rain_wiper_state_t  rain_wiper_state       = RAIN_WIPER_STATE_IDLE;
static uint8_t             rain_wiper_initialized = 0U;

wiper_status_t rain_wiper_init(void)
{
    if (rain_wiper_initialized != 0U) {
        return WIPER_OK;
    }

    BSP_TIM3_Init();
    BSP_TIM3_StartPWM();
    rain_wiper_initialized = 1U;
    rain_wiper_state       = RAIN_WIPER_STATE_IDLE;
    BSP_Servo_SetAngle(current_angle);
    return WIPER_OK;
}

wiper_status_t rain_wiper_set_angle(uint16_t angle)
{
    if (rain_wiper_initialized == 0U) {
        if (rain_wiper_init() != WIPER_OK) {
            rain_wiper_state = RAIN_WIPER_STATE_ERROR;
            return WIPER_ERROR;
        }
    }

    if (angle > 180U) {
        angle = 180U;
    }

    current_angle    = angle;
    rain_wiper_state = RAIN_WIPER_STATE_MOVING;
    BSP_Servo_SetAngle(current_angle);
    rain_wiper_state = RAIN_WIPER_STATE_IDLE;
    return WIPER_OK;
}

uint16_t rain_wiper_get_angle(void)
{
    return current_angle;
}

wiper_status_t rain_wiper_move_min(void)
{
    return rain_wiper_set_angle(0U);
}

wiper_status_t rain_wiper_move_max(void)
{
    return rain_wiper_set_angle(180U);
}

wiper_status_t rain_wiper_move_neutral(void)
{
    return rain_wiper_set_angle(90U);
}

rain_wiper_state_t rain_wiper_get_state(void)
{
    return rain_wiper_state;
}

wiper_status_t rain_wiper_deinit(void)
{
    rain_wiper_initialized = 0U;
    rain_wiper_state       = RAIN_WIPER_STATE_IDLE;
    return WIPER_OK;
}
