#include "door_locker.h"
#include "../../BSP/inc/bsp_gpio.h"

void door_locker_set(uint8_t on)
{
    if (on != 0u) {
        BSP_DoorRelay_On();
    } else {
        BSP_DoorRelay_Off();
    }
}
