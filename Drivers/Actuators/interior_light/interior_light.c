#include "interior_light.h"
#include "../../BSP/inc/bsp_gpio.h"

void interior_light_set(uint8_t on)
{
    BSP_InteriorLight_Set(on);
}
