#include "button_indicator_left.h"
#include "../../BSP/inc/bsp_gpio.h"

uint8_t button_indicator_left_is_pressed(void)
{
    return BSP_Button_IndicatorLeft_IsPressed();
}
