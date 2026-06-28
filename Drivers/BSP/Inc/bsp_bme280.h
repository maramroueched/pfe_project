/**
 ******************************************************************************
 * @file    : bsp_bme280.h
 * @brief   : BSP driver for Bosch BME280 (temperature, humidity, pressure)
 * @note    : I2C addresses 0x76 (SDO=GND) or 0x77 (SDO=VCC).
 *            Used by ECU_ECS — Environmental & Comfort System.
 ******************************************************************************
 */

#ifndef BSP_BME280_H
#define BSP_BME280_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "cmsis_os2.h"

/** Create the I2C mutex — call once before BSP_BME280_Init(). */
void BSP_BME280_MutexCreate(void);

/**
 * @brief Probe and configure the BME280 on I2C2 then I2C1.
 * @return 1 if sensor found and configured, 0 otherwise.
 */
uint8_t BSP_BME280_Init(void);

/** @return 1 if a BME280 was detected during the last successful init. */
uint8_t BSP_BME280_IsPresent(void);

/**
 * @brief Read compensated environmental values.
 * @param temp_c   Temperature in °C (output)
 * @param hum_pct  Relative humidity in % (output)
 * @param press_pa Atmospheric pressure in Pa (output)
 * @return 1 on success, 0 on I2C error or sensor absent.
 */
uint8_t BSP_BME280_Read(float *temp_c, float *hum_pct, float *press_pa);

#ifdef __cplusplus
}
#endif

#endif /* BSP_BME280_H */
