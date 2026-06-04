#include "button_horn.h"
#include "../../BSP/inc/bsp_gpio.h"

uint8_t button_horn_is_pressed(void)
{
    return BSP_Button_Horn_IsPressed();
}
