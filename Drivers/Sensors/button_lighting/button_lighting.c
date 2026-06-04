#include "button_lighting.h"
#include "../../BSP/inc/bsp_gpio.h"

uint8_t button_lighting_is_pressed(void)
{
    return BSP_Button_Lighting_IsPressed();
}
