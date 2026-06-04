#include "door_sensor.h"
#include "../../BSP/inc/bsp_gpio.h"

uint8_t door_sensor_is_active(void)
{
    return BSP_DoorSensor_IsActive();
}
