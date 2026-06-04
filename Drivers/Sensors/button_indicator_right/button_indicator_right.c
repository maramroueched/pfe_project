#include "button_indicator_right.h"
#include "../../BSP/inc/bsp_gpio.h"

uint8_t button_indicator_right_is_pressed(void)
{
    return BSP_Button_IndicatorRight_IsPressed();
}
