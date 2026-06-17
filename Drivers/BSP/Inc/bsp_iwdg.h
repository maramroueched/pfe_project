#ifndef BSP_IWDG_H
#define BSP_IWDG_H

/*
 * bsp_iwdg.h — BSP independent-watchdog driver (MCAL).
 *
 * Thin register-level driver for the STM32F407 IWDG. The HAL IWDG module is not
 * shipped in this project's Drivers tree, so the peripheral is driven directly
 * (it is a 3-register peripheral). The WdgM logic lives one layer up in
 * Power/watchdog.c and only ever calls these two functions — it never touches
 * the hardware itself.
 *
 * Once started, the IWDG cannot be stopped except by reset: if BSP_IWDG_Refresh()
 * is not called within the configured timeout, the MCU is reset.
 */

/** Configure and start the IWDG (~2 s timeout on the ~32 kHz LSI). */
void BSP_IWDG_Init(void);

/** Reload the IWDG down-counter ("kick"). Must be called periodically. */
void BSP_IWDG_Refresh(void);

#endif /* BSP_IWDG_H */
