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
    /* Fatal stop: disable interrupts (Cortex-M4 CPSID I, no header dependency,
     * R1-compliant) and spin.
     *
     * This is INTENTIONAL and, with the IWDG now running (Power/watchdog.c +
     * bsp_iwdg.c), it is a CONTROLLED reset rather than a permanent freeze:
     * CPSID I stops SysTick/FreeRTOS, so the watchdog supervisor can no longer
     * refresh the IWDG; the IWDG (independent LSI clock, unaffected by CPSID)
     * then resets the MCU within its ~2 s timeout, restarting cleanly. */
    __asm volatile("cpsid i" ::: "memory");
    while (1) {
        /* Wait for the IWDG hardware reset. */
    }
}

