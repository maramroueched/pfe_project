/**
  ******************************************************************************
  * @file           : vehicle_actuators.h
  * @brief          : Vehicle Actuators Facade
  *                   Single include for all actuator functions.
  *                   Does NOT include stm32f4xx_hal.h — all types are BSP-level.
  ******************************************************************************
  */

#ifndef VEHICLE_ACTUATORS_H
#define VEHICLE_ACTUATORS_H

#include <stdint.h>

/* Individual actuator drivers (each includes only bsp_gpio.h / bsp_timer.h) */
#include "headlight/headlight.h"
#include "interior_light/interior_light.h"
#include "indicator_left/indicator_left.h"
#include "indicator_right/indicator_right.h"
#include "buzzer/buzzer.h"
#include "door_locker/door_locker.h"
#include "rain_wiper/rain_wiper.h"   /* exposes wiper_status_t */

/* Facade functions — delegate to individual drivers */
void           vehicle_headlight_set(uint8_t on);
void           vehicle_rear_light_set(uint8_t on);
void           vehicle_interior_light_set(uint8_t on);
void           vehicle_indicator_left_set(uint8_t on);
void           vehicle_indicator_right_set(uint8_t on);
void           vehicle_buzzer_set(uint8_t on);
void           vehicle_door_relay_set(uint8_t on);

wiper_status_t vehicle_rain_wiper_set_angle(uint16_t angle);
wiper_status_t vehicle_rain_wiper_move_min(void);
wiper_status_t vehicle_rain_wiper_move_max(void);
wiper_status_t vehicle_rain_wiper_move_neutral(void);

#endif /* VEHICLE_ACTUATORS_H */
