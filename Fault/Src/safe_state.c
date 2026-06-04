#include "safe_state.h"
#include "stm32f4xx_hal.h"
#include <stdio.h>

void SafeState_EnterDegraded(void)
{
    printf("[SAFE STATE] Entering Degraded Mode!\r\n");
    /* Implémenter la logique du mode dégradé si besoin (par ex, limiter vitesse, désactiver BCM...) */
}

void SafeState_EnterShutdown(void)
{
    printf("[SAFE STATE] Entering Shutdown Mode!\r\n");
    __disable_irq();
    while (1) {
        /* Infinite loop for fatal error */
    }
}
