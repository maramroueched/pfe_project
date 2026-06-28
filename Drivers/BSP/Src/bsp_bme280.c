/**
 ******************************************************************************
 * @file    : bsp_bme280.c
 * @brief   : Bosch BME280 I2C driver (compensation per datasheet)
 ******************************************************************************
 */

#include "bsp_bme280.h"
#include "i2c.h"
#include "stm32f4xx_hal.h"
#include <string.h>

/* ── Register map ──────────────────────────────────────────────────────── */
#define BME280_REG_CHIP_ID      0xD0u
#define BME280_REG_RESET        0xE0u
#define BME280_REG_CTRL_HUM     0xF2u
#define BME280_REG_STATUS       0xF3u
#define BME280_REG_CTRL_MEAS    0xF4u
#define BME280_REG_CONFIG       0xF5u
#define BME280_REG_PRESS_MSB    0xF7u
#define BME280_REG_CALIB00      0x88u
#define BME280_REG_CALIB_H1     0xA1u
#define BME280_REG_CALIB_H2     0xE1u

#define BME280_CHIP_ID          0x60u
#define BME280_RESET_CMD        0xB6u

#define BME280_ADDR_PRIMARY     0x76u
#define BME280_ADDR_SECONDARY   0x77u

#define BME280_I2C_TIMEOUT_MS   10u

/* ── Calibration coefficients ────────────────────────────────────────────── */
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
    uint8_t  dig_H1;
    int16_t  dig_H2;
    uint8_t  dig_H3;
    int16_t  dig_H4;
    int16_t  dig_H5;
    int8_t   dig_H6;
} bme280_calib_t;

static I2C_HandleTypeDef *s_bme_i2c  = NULL;
static uint8_t            s_bme_addr = 0u;
static uint8_t            s_present  = 0u;
static bme280_calib_t     s_calib    = {0};
static osMutexId_t        s_i2c_mutex = NULL;
static int32_t            s_t_fine    = 0;

void BSP_BME280_MutexCreate(void)
{
    if (s_i2c_mutex == NULL) {
        s_i2c_mutex = osMutexNew(NULL);
    }
}

uint8_t BSP_BME280_IsPresent(void)
{
    return s_present;
}

static uint8_t bme280_read_reg(I2C_HandleTypeDef *bus, uint8_t addr,
                             uint8_t reg, uint8_t *val)
{
    return (HAL_I2C_Mem_Read(bus, (uint16_t)(addr << 1u), reg,
                             I2C_MEMADD_SIZE_8BIT, val, 1u,
                             BME280_I2C_TIMEOUT_MS) == HAL_OK) ? 1u : 0u;
}

static uint8_t bme280_write_reg(I2C_HandleTypeDef *bus, uint8_t addr,
                                uint8_t reg, uint8_t val)
{
    return (HAL_I2C_Mem_Write(bus, (uint16_t)(addr << 1u), reg,
                              I2C_MEMADD_SIZE_8BIT, &val, 1u,
                              BME280_I2C_TIMEOUT_MS) == HAL_OK) ? 1u : 0u;
}

static uint8_t bme280_read_block(I2C_HandleTypeDef *bus, uint8_t addr,
                                 uint8_t reg, uint8_t *buf, uint16_t len)
{
    return (HAL_I2C_Mem_Read(bus, (uint16_t)(addr << 1u), reg,
                             I2C_MEMADD_SIZE_8BIT, buf, len,
                             BME280_I2C_TIMEOUT_MS) == HAL_OK) ? 1u : 0u;
}

static uint8_t bme280_load_calibration(I2C_HandleTypeDef *bus, uint8_t addr)
{
    uint8_t cal1[26] = {0};
    uint8_t cal2[7]  = {0};

    if (!bme280_read_block(bus, addr, BME280_REG_CALIB00, cal1, 26u)) {
        return 0u;
    }
    if (!bme280_read_reg(bus, addr, BME280_REG_CALIB_H1, &s_calib.dig_H1)) {
        return 0u;
    }
    if (!bme280_read_block(bus, addr, BME280_REG_CALIB_H2, cal2, 7u)) {
        return 0u;
    }

    s_calib.dig_T1 = (uint16_t)((cal1[1] << 8) | cal1[0]);
    s_calib.dig_T2 = (int16_t)((cal1[3] << 8) | cal1[2]);
    s_calib.dig_T3 = (int16_t)((cal1[5] << 8) | cal1[4]);
    s_calib.dig_P1 = (uint16_t)((cal1[7] << 8) | cal1[6]);
    s_calib.dig_P2 = (int16_t)((cal1[9] << 8) | cal1[8]);
    s_calib.dig_P3 = (int16_t)((cal1[11] << 8) | cal1[10]);
    s_calib.dig_P4 = (int16_t)((cal1[13] << 8) | cal1[12]);
    s_calib.dig_P5 = (int16_t)((cal1[15] << 8) | cal1[14]);
    s_calib.dig_P6 = (int16_t)((cal1[17] << 8) | cal1[16]);
    s_calib.dig_P7 = (int16_t)((cal1[19] << 8) | cal1[18]);
    s_calib.dig_P8 = (int16_t)((cal1[21] << 8) | cal1[20]);
    s_calib.dig_P9 = (int16_t)((cal1[23] << 8) | cal1[22]);

    s_calib.dig_H2 = (int16_t)((cal2[1] << 8) | cal2[0]);
    s_calib.dig_H3 = cal2[2];
    s_calib.dig_H4 = (int16_t)((cal2[3] << 4) | (cal2[4] & 0x0Fu));
    s_calib.dig_H5 = (int16_t)((cal2[5] << 4) | (cal2[4] >> 4));
    s_calib.dig_H6 = (int8_t)cal2[6];

    return 1u;
}

static uint8_t bme280_try_bus(I2C_HandleTypeDef *bus, uint8_t addr)
{
    if (HAL_I2C_IsDeviceReady(bus, (uint16_t)(addr << 1u), 3u, 50u) != HAL_OK) {
        return 0u;
    }

    uint8_t chip_id = 0u;
    if (!bme280_read_reg(bus, addr, BME280_REG_CHIP_ID, &chip_id)) {
        return 0u;
    }
    if (chip_id != BME280_CHIP_ID) {
        return 0u;
    }

    if (!bme280_write_reg(bus, addr, BME280_REG_RESET, BME280_RESET_CMD)) {
        return 0u;
    }
    HAL_Delay(10);

    if (!bme280_load_calibration(bus, addr)) {
        return 0u;
    }

    /* Humidity oversampling ×1, temp ×2, press ×16, forced mode */
    if (!bme280_write_reg(bus, addr, BME280_REG_CTRL_HUM, 0x01u)) {
        return 0u;
    }
    if (!bme280_write_reg(bus, addr, BME280_REG_CONFIG, 0xA0u)) {
        return 0u;
    }

    s_bme_i2c  = bus;
    s_bme_addr = addr;
    s_present  = 1u;
    return 1u;
}

uint8_t BSP_BME280_Init(void)
{
    s_present  = 0u;
    s_bme_i2c  = NULL;
    s_bme_addr = 0u;

    const uint8_t addrs[2] = {BME280_ADDR_PRIMARY, BME280_ADDR_SECONDARY};
    I2C_HandleTypeDef *buses[2] = {&hi2c2, &hi2c1};

    for (uint8_t b = 0u; b < 2u; b++) {
        for (uint8_t a = 0u; a < 2u; a++) {
            if (bme280_try_bus(buses[b], addrs[a])) {
                return 1u;
            }
        }
    }
    return 0u;
}

static int32_t bme280_compensate_temp(int32_t adc_T)
{
    int32_t var1 = ((((adc_T >> 3) - ((int32_t)s_calib.dig_T1 << 1))) *
                    ((int32_t)s_calib.dig_T2)) >> 11;
    int32_t var2 = (((((adc_T >> 4) - ((int32_t)s_calib.dig_T1)) *
                      ((adc_T >> 4) - ((int32_t)s_calib.dig_T1))) >> 12) *
                    ((int32_t)s_calib.dig_T3)) >> 14;
    s_t_fine = var1 + var2;
    return (s_t_fine * 5 + 128) >> 8;
}

static uint32_t bme280_compensate_press(int32_t adc_P)
{
    int64_t var1 = ((int64_t)s_t_fine) - 128000;
    int64_t var2 = var1 * var1 * (int64_t)s_calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)s_calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)s_calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)s_calib.dig_P3) >> 8) +
           ((var1 * (int64_t)s_calib.dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1) * ((int64_t)s_calib.dig_P1)) >> 33;
    if (var1 == 0) {
        return 0u;
    }
    int64_t p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)s_calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)s_calib.dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)s_calib.dig_P7) << 4);
    return (uint32_t)(p / 256);
}

static uint32_t bme280_compensate_hum(int32_t adc_H)
{
    int32_t v_x1_u32r = s_t_fine - ((int32_t)76800);
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)s_calib.dig_H4) << 20) -
                     (((int32_t)s_calib.dig_H5) * v_x1_u32r)) +
                    ((int32_t)16384)) >> 15) *
                  (((((((v_x1_u32r * ((int32_t)s_calib.dig_H6)) >> 10) *
                       (((v_x1_u32r * ((int32_t)s_calib.dig_H3)) >> 11) +
                        ((int32_t)32768))) >> 10) + ((int32_t)2097152)) *
                    ((int32_t)s_calib.dig_H2) + 8192) >> 14));
    v_x1_u32r = v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) *
                              ((int32_t)s_calib.dig_H1)) >> 4);
    v_x1_u32r = (v_x1_u32r < 0) ? 0 : v_x1_u32r;
    v_x1_u32r = (v_x1_u32r > 419430400) ? 419430400 : v_x1_u32r;
    return (uint32_t)(v_x1_u32r >> 12);
}

uint8_t BSP_BME280_Read(float *temp_c, float *hum_pct, float *press_pa)
{
    if (!s_present || s_bme_i2c == NULL) {
        return 0u;
    }

    if (s_i2c_mutex != NULL) {
        if (osMutexAcquire(s_i2c_mutex, 10u) != osOK) {
            return 0u;
        }
    }

    uint8_t ok = 0u;

    /* Trigger forced measurement: temp ×2, press ×16, mode=forced(01) */
    if (bme280_write_reg(s_bme_i2c, s_bme_addr, BME280_REG_CTRL_MEAS, 0x25u)) {
        uint8_t raw[8] = {0};
        if (bme280_read_block(s_bme_i2c, s_bme_addr, BME280_REG_PRESS_MSB, raw, 8u)) {
            int32_t adc_P = (int32_t)((((uint32_t)raw[0] << 12) |
                                       ((uint32_t)raw[1] << 4) |
                                       ((uint32_t)raw[2] >> 4)));
            int32_t adc_T = (int32_t)((((uint32_t)raw[3] << 12) |
                                       ((uint32_t)raw[4] << 4) |
                                       ((uint32_t)raw[5] >> 4)));
            int32_t adc_H = (int32_t)((((uint32_t)raw[6] << 8) | raw[7]));

            int32_t t_comp = bme280_compensate_temp(adc_T);
            uint32_t p_comp = bme280_compensate_press(adc_P);
            uint32_t h_comp = bme280_compensate_hum(adc_H);

            *temp_c   = (float)t_comp / 100.0f;
            *press_pa = (float)p_comp / 256.0f;
            *hum_pct  = (float)h_comp / 1024.0f;
            ok = 1u;
        }
    }

    if (s_i2c_mutex != NULL) {
        osMutexRelease(s_i2c_mutex);
    }
    return ok;
}
