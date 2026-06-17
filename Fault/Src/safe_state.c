#include "safe_state.h"
#include "app_log.h"  /* R6: LOG_DEBUG macro */

void SafeState_EnterDegraded(void)
{
    LOG_DEBUG("[SAFE STATE] Entering Degraded Mode!\r\n");
    /* Implémenter la logique du mode dégradé si besoin (par ex, limiter vitesse, désactiver BCM...) */
}

void SafeState_EnterShutdown(void)
{
    LOG_DEBUG("[SAFE STATE] Entering Shutdown Mode!\r\n");
    /* Disable all interrupts — Cortex-M4 CPSID I instruction.
     * Equivalent to __disable_irq() without any header dependency (R1 compliant). */
    __asm volatile("cpsid i" ::: "memory");
    while (1) {
        /* Infinite loop for fatal error */
    }
}

