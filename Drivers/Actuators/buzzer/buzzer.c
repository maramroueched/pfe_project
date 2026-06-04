#include "buzzer.h"
#include "../../BSP/inc/bsp_gpio.h"

void buzzer_set(uint8_t on)
{
    BSP_Buzzer_Set(on);
}
