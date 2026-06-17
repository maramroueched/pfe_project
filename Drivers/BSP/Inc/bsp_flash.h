#ifndef BSP_FLASH_H
#define BSP_FLASH_H

/*
 * bsp_flash.h — BSP internal-flash abstraction (MCAL).
 *
 * Thin wrapper over the HAL flash API, used for the SEAT profile storage. Split
 * out of the (monolithic) bsp_gpio.c so flash, GPIO, ADC and I2C no longer share
 * one translation unit.
 */

#include <stdint.h>

void    BSP_Flash_Unlock(void);
void    BSP_Flash_Lock(void);
uint8_t BSP_Flash_EraseSector(uint32_t sector);
uint8_t BSP_Flash_WriteWord(uint32_t address, uint32_t data);

#endif /* BSP_FLASH_H */
