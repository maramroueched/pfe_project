#include "indicator_right.h"
#include "../../BSP/inc/bsp_gpio.h"

void indicator_right_set(uint8_t on)
{
    BSP_IndicatorRight_Set(on);
}
