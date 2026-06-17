/*
 * bsp_flash.c — STM32F407 internal-flash BSP (SEAT profile storage).
 * Extracted from bsp_gpio.c to de-monolithise the BSP.
 */
#include "bsp_flash.h"
#include "main.h"   /* HAL_FLASH_* */

void BSP_Flash_Unlock(void)
{
    HAL_FLASH_Unlock();
}

void BSP_Flash_Lock(void)
{
    HAL_FLASH_Lock();
}

uint8_t BSP_Flash_EraseSector(uint32_t sector)
{
    FLASH_EraseInitTypeDef erase = {
        .TypeErase    = FLASH_TYPEERASE_SECTORS,
        .VoltageRange = FLASH_VOLTAGE_RANGE_3,
        .Sector       = sector,
        .NbSectors    = 1u
    };
    uint32_t err = 0u;
    if (HAL_FLASHEx_Erase(&erase, &err) != HAL_OK) {
        return 0u;
    }
    return 1u;
}

uint8_t BSP_Flash_WriteWord(uint32_t address, uint32_t data)
{
    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address, (uint64_t)data) == HAL_OK) {
        return 1u;
    }
    return 0u;
}
