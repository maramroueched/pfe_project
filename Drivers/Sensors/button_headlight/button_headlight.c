#include "button_headlight.h"
#include "../../BSP/inc/bsp_gpio.h"

uint8_t button_headlight_is_pressed(void)
{
    return BSP_Button_Headlight_IsPressed();
}
