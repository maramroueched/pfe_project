/*
 * bsp_iwdg.c — STM32F407 independent watchdog, register-level (no HAL module).
 *
 * LSI ~= 32 kHz. Prescaler /64 -> ~500 Hz (2 ms/tick). Reload 1000 -> ~2 s
 * timeout. The WdgM (Power/watchdog.c) must refresh well inside that window.
 */
#include "bsp_iwdg.h"
#include "stm32f4xx.h"

/* Key register values (RM0090). */
#define IWDG_KEY_ENABLE_ACCESS  0x5555u
#define IWDG_KEY_START          0xCCCCu
#define IWDG_KEY_REFRESH        0xAAAAu

#define IWDG_PRESCALER_DIV64    0x04u   /* PR=4 -> /64 */
#define IWDG_RELOAD_2S          1000u   /* 1000 * (64/32000 s) = 2.0 s */

void BSP_IWDG_Init(void)
{
    /* ── Freeze IWDG when the debugger halts the core ──────────────────────
     * Without this, IWDG keeps counting during a debug pause and resets
     * the MCU if you stay suspended > 2 s. DBGMCU->APB1FZ bit 12 = IWDG stop.
     * Reference: RM0090 §38.16.2 "Debug support for low-power modes". */
    SET_BIT(DBGMCU->APB1FZ, DBGMCU_APB1_FZ_DBG_IWDG_STOP);

    IWDG->KR  = IWDG_KEY_ENABLE_ACCESS;  /* unlock PR/RLR */
    IWDG->PR  = IWDG_PRESCALER_DIV64;
    IWDG->RLR = IWDG_RELOAD_2S;

    /* Wait for the registers to be updated (PVU/RVU clear in SR).
     * Normally takes 2-3 LSI cycles (~100 µs). Timeout guards against
     * indefinite hang when FreeRTOS is already running. */
    volatile uint32_t timeout = 10000u;
    while ((IWDG->SR != 0u) && (timeout > 0u)) {
        timeout--;
    }

    IWDG->KR = IWDG_KEY_REFRESH;         /* load the counter */
    IWDG->KR = IWDG_KEY_START;           /* start — cannot be stopped now */
}

void BSP_IWDG_Refresh(void)
{
    IWDG->KR = IWDG_KEY_REFRESH;
}
