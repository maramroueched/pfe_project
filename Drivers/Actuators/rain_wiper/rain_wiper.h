/**
  ******************************************************************************
  * @file           : rain_wiper.h
  * @brief          : Rain Wiper (Servo) Driver Header
  *                   Hardware access via BSP only — stm32f4xx_hal.h NOT included.
  ******************************************************************************
  */

#ifndef RAIN_WIPER_H
#define RAIN_WIPER_H

#include <stdint.h>
/* BSP timer abstraction (no HAL header needed here) */
#include "../../BSP/inc/bsp_timer.h"

/* Driver-local status type — keeps HAL out of the driver API */
typedef enum {
    WIPER_OK    = 0,
    WIPER_ERROR = 1
} wiper_status_t;

typedef enum {
    RAIN_WIPER_STATE_IDLE   = 0,
    RAIN_WIPER_STATE_MOVING = 1,
    RAIN_WIPER_STATE_ERROR  = 2
} rain_wiper_state_t;

wiper_status_t     rain_wiper_init(void);
wiper_status_t     rain_wiper_set_angle(uint16_t angle);
uint16_t           rain_wiper_get_angle(void);
wiper_status_t     rain_wiper_move_min(void);
wiper_status_t     rain_wiper_move_max(void);
wiper_status_t     rain_wiper_move_neutral(void);
rain_wiper_state_t rain_wiper_get_state(void);
wiper_status_t     rain_wiper_deinit(void);

#endif /* RAIN_WIPER_H */
