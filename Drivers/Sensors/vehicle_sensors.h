#ifndef VEHICLE_SENSORS_H
#define VEHICLE_SENSORS_H

#include <stdint.h>

#include "door_sensor/door_sensor.h"
#include "button_headlight/button_headlight.h"
#include "button_lighting/button_lighting.h"
#include "button_indicator_left/button_indicator_left.h"
#include "button_indicator_right/button_indicator_right.h"
#include "button_horn/button_horn.h"
#include "rain_sensor/rain_sensor.h"

uint8_t vehicle_door_sensor_is_active(void);
uint8_t vehicle_rain_sensor_is_raining(void);

uint8_t vehicle_headlight_button_is_pressed(void);
uint8_t vehicle_lighting_button_is_pressed(void);
uint8_t vehicle_indicator_left_button_is_pressed(void);
uint8_t vehicle_indicator_right_button_is_pressed(void);
uint8_t vehicle_horn_button_is_pressed(void);

#endif /* VEHICLE_SENSORS_H */
