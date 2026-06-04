#include "indicator_left.h"
#include "../../BSP/inc/bsp_gpio.h"

void indicator_left_set(uint8_t on)
{
    BSP_IndicatorLeft_Set(on);
}
