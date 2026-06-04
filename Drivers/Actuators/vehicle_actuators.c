/**
  ******************************************************************************
  * @file           : vehicle_actuators.c
  * @brief          : Vehicle Actuators Facade — pure delegation to individual drivers
  ******************************************************************************
  */

#include "vehicle_actuators.h"

void vehicle_headlight_set(uint8_t on)
{
    headlight_set(on);
}

void vehicle_rear_light_set(uint8_t on)
{
    rear_light_set(on);
}

void vehicle_interior_light_set(uint8_t on)
{
    interior_light_set(on);
}

void vehicle_indicator_left_set(uint8_t on)
{
    indicator_left_set(on);
}

void vehicle_indicator_right_set(uint8_t on)
{
    indicator_right_set(on);
}

void vehicle_buzzer_set(uint8_t on)
{
    buzzer_set(on);
}

void vehicle_door_relay_set(uint8_t on)
{
    door_locker_set(on);
}

wiper_status_t vehicle_rain_wiper_set_angle(uint16_t angle)
{
    return rain_wiper_set_angle(angle);
}

wiper_status_t vehicle_rain_wiper_move_min(void)
{
    return rain_wiper_move_min();
}

wiper_status_t vehicle_rain_wiper_move_max(void)
{
    return rain_wiper_move_max();
}

wiper_status_t vehicle_rain_wiper_move_neutral(void)
{
    return rain_wiper_move_neutral();
}
