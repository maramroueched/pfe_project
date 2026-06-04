#include "vehicle_sensors.h"
#include "rain_sensor/rain_sensor.h"

uint8_t vehicle_door_sensor_is_active(void)
{
    return door_sensor_is_active();
}

uint8_t vehicle_rain_sensor_is_raining(void)
{
    return (uint8_t)rain_sensor_is_raining();
}

uint8_t vehicle_headlight_button_is_pressed(void)
{
    return button_headlight_is_pressed();
}

uint8_t vehicle_lighting_button_is_pressed(void)
{
    return button_lighting_is_pressed();
}

uint8_t vehicle_indicator_left_button_is_pressed(void)
{
    return button_indicator_left_is_pressed();
}

uint8_t vehicle_indicator_right_button_is_pressed(void)
{
    return button_indicator_right_is_pressed();
}

uint8_t vehicle_horn_button_is_pressed(void)
{
    return button_horn_is_pressed();
}
