#include "headlight.h"
#include "../../BSP/inc/bsp_gpio.h"

void headlight_set(uint8_t on)
{
    BSP_Headlight_Set(on);
}

void rear_light_set(uint8_t on)
{
    BSP_RearLight_Set(on);
}
