/**
 ******************************************************************************
 * @file    : ecs_sensor.c
 * @brief   : ECU_ECS sensor task — BME280 acquisition & comfort logic
 *
 * Pipeline (100 ms) :
 *   1. Lecture BME280 (température, humidité, pression)
 *   2. Calcul point de rosée (Magnus) — anti-buée pare-brise HVAC
 *   3. Estimation altitude barométrique
 *   4. Détection confort cabine (froid / chaud / humidité élevée)
 *   5. Publication DataBus
 *
 * @note WCET cible : 1–5 ms (I2C forced-mode + compensation)
 ******************************************************************************
 */

#include <math.h>
#include <string.h>
#include "ecs_sensor.h"
#include "app_log.h"
#include "app_config.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "watchdog.h"
#include "signals.h"
#include "bsp_bme280.h"
#include "wcet_monitor.h"

static osThreadId_t s_task_id = NULL;
static int          s_wdg_id  = WDG_INVALID_ID;
static ECS_Data_t   s_ecs_data = {0};

#if ECS_BME280_PRESENT
static uint8_t  s_i2c_fail_count = 0u;
static uint32_t s_retry_tick    = 0u;
#define ECS_BME280_RETRY_MS  2000u
#endif

/* Magnus formula — point de rosée (°C) */
static float ecs_dew_point(float temp_c, float hum_pct)
{
    if (hum_pct <= 0.0f || hum_pct > 100.0f) {
        return temp_c;
    }
    const float a = 17.27f;
    const float b = 237.7f;
    float alpha = ((a * temp_c) / (b + temp_c)) + logf(hum_pct / 100.0f);
    return (b * alpha) / (a - alpha);
}

/* Altitude barométrique simplifiée (modèle ISA, réf. 101325 Pa) */
static float ecs_altitude_m(float pressure_pa)
{
    if (pressure_pa <= 0.0f) {
        return 0.0f;
    }
    return 44330.0f * (1.0f - powf(pressure_pa / 101325.0f, 0.1903f));
}

static void ecs_apply_degraded_model(void)
{
    s_ecs_data.temp_c       = ECS_DEGRADED_TEMP_C;
    s_ecs_data.humidity_pct = ECS_DEGRADED_HUMIDITY_PCT;
    s_ecs_data.pressure_pa  = ECS_DEGRADED_PRESSURE_PA;
}

static void ecs_update_comfort_flags(void)
{
    s_ecs_data.comfort_cold_flag  =
        (s_ecs_data.temp_c < ECS_COMFORT_TEMP_MIN_C) ? 1u : 0u;
    s_ecs_data.comfort_hot_flag   =
        (s_ecs_data.temp_c > ECS_COMFORT_TEMP_MAX_C) ? 1u : 0u;
    s_ecs_data.high_humidity_flag =
        (s_ecs_data.humidity_pct > ECS_HIGH_HUMIDITY_PCT) ? 1u : 0u;
}

static void ecs_publish_databus(void)
{
    signal_value_t sv;

    sv.s16 = (int16_t)(s_ecs_data.temp_c * 10.0f);
    DataBus_Write(SIGNAL_ECS_TEMP_C, &sv);

    sv.u16 = (uint16_t)(s_ecs_data.humidity_pct * 100.0f);
    DataBus_Write(SIGNAL_ECS_HUMIDITY, &sv);

    sv.u32 = (uint32_t)s_ecs_data.pressure_pa;
    DataBus_Write(SIGNAL_ECS_PRESSURE_PA, &sv);

    sv.s16 = (int16_t)(s_ecs_data.dew_point_c * 10.0f);
    DataBus_Write(SIGNAL_ECS_DEW_POINT_C, &sv);

    sv.s16 = (int16_t)(s_ecs_data.altitude_m);
    DataBus_Write(SIGNAL_ECS_ALTITUDE_M, &sv);

    sv.u8 = s_ecs_data.sensor_fault_flag;
    DataBus_Write(SIGNAL_ECS_SENSOR_FAULT, &sv);

    sv.u8 = s_ecs_data.comfort_cold_flag;
    DataBus_Write(SIGNAL_ECS_COMFORT_COLD, &sv);

    sv.u8 = s_ecs_data.comfort_hot_flag;
    DataBus_Write(SIGNAL_ECS_COMFORT_HOT, &sv);

    sv.u8 = s_ecs_data.high_humidity_flag;
    DataBus_Write(SIGNAL_ECS_HIGH_HUMIDITY, &sv);
}

static void ecs_read_sensor(void)
{
#if !ECS_BME280_PRESENT
    ecs_apply_degraded_model();
    s_ecs_data.sensor_fault_flag = 0u;
    return;
#else
    float temp = 0.0f, hum = 0.0f, press = 0.0f;

    if (BSP_BME280_Read(&temp, &hum, &press)) {
        s_ecs_data.temp_c       = temp;
        s_ecs_data.humidity_pct = hum;
        s_ecs_data.pressure_pa  = press;
        s_ecs_data.sensor_fault_flag = 0u;
        s_i2c_fail_count = 0u;
        return;
    }

    s_i2c_fail_count++;
    if (s_i2c_fail_count >= ECS_I2C_FAIL_THRESHOLD) {
        s_ecs_data.sensor_fault_flag = 1u;
        s_ecs_data.fault_count++;
        Fault_Report(FAULT_ECS_SENSOR_TIMEOUT, FAULT_SEVERITY_WARNING);
        ecs_apply_degraded_model();

        uint32_t now = osKernelGetTickCount();
        if ((now - s_retry_tick) >= ECS_BME280_RETRY_MS) {
            s_retry_tick = now;
            if (BSP_BME280_Init()) {
                s_i2c_fail_count = 0u;
                s_ecs_data.sensor_fault_flag = 0u;
            } else {
                Fault_Report(FAULT_ECS_BME280_FAIL, FAULT_SEVERITY_WARNING);
            }
        }
    }
#endif
}

void ecs_sensor_task_fn(void *argument)
{
    (void)argument;

    for (;;) {
        WCET_START(TASK_ECS_SENSOR);

        ecs_read_sensor();

        s_ecs_data.dew_point_c = ecs_dew_point(s_ecs_data.temp_c,
                                               s_ecs_data.humidity_pct);
        s_ecs_data.altitude_m  = ecs_altitude_m(s_ecs_data.pressure_pa);
        ecs_update_comfort_flags();
        ecs_publish_databus();

        s_ecs_data.cycle_count++;

#if APP_DEBUG_PRINTF && APP_LOG_ECS && !MEASURE_QUIET
        if ((s_ecs_data.cycle_count % 10u) == 0u) {
            LOG_ECS("[ECS] T=%.1f°C HR=%.1f%% P=%.0fPa dew=%.1f°C alt=%.0fm fault=%u\r\n",
                    (double)s_ecs_data.temp_c,
                    (double)s_ecs_data.humidity_pct,
                    (double)s_ecs_data.pressure_pa,
                    (double)s_ecs_data.dew_point_c,
                    (double)s_ecs_data.altitude_m,
                    (unsigned)s_ecs_data.sensor_fault_flag);
        }
#endif

        Watchdog_Kick(s_wdg_id);
        WCET_STOP(TASK_ECS_SENSOR);
        osDelay(ECS_SENSOR_TASK_PERIOD_MS);
    }
}

osStatus_t ecs_sensor_task_init(void)
{
    memset(&s_ecs_data, 0, sizeof(s_ecs_data));

#if ECS_BME280_PRESENT
    BSP_BME280_MutexCreate();
    if (!BSP_BME280_Init()) {
        LOG_ECS("[ECS] BME280 not found — degraded model active\r\n");
        s_ecs_data.sensor_fault_flag = 1u;
        ecs_apply_degraded_model();
    } else {
        LOG_ECS("[ECS] BME280 initialized OK\r\n");
    }
#else
    LOG_ECS("[ECS] BME280 disabled (ECS_BME280_PRESENT=0) — simulated cabin\r\n");
    ecs_apply_degraded_model();
#endif

    return osOK;
}

osStatus_t ecs_sensor_task_start(void)
{
    if (s_task_id != NULL) {
        return osErrorResource;
    }

    const osThreadAttr_t attr = {
        .name       = ECS_SENSOR_TASK_NAME,
        .stack_size = ECS_SENSOR_TASK_STACK_SIZE,
        .priority   = ECS_SENSOR_TASK_PRIORITY,
    };
    s_task_id = osThreadNew(ecs_sensor_task_fn, NULL, &attr);
    if (s_task_id == NULL) {
        Fault_Report(FAULT_ECS_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }

    Scheduler_RegisterTask((TaskHandle_t)s_task_id,
                           ECS_SENSOR_TASK_PERIOD_MS,
                           ECS_SENSOR_TASK_WCET_US);

    s_wdg_id = Watchdog_RegisterTask("ECU_ECS");

    LOG_ECS("[ECS] Task created, period=%ums, wcet_budget=%uus\r\n",
            (unsigned)ECS_SENSOR_TASK_PERIOD_MS,
            (unsigned)ECS_SENSOR_TASK_WCET_US);
    return osOK;
}

osStatus_t ecs_sensor_task_stop(void)
{
    if (s_task_id == NULL) {
        return osErrorResource;
    }
    if (osThreadTerminate(s_task_id) != osOK) {
        return osError;
    }
    s_task_id = NULL;
    return osOK;
}

const ECS_Data_t *ecs_sensor_task_get_data(void)
{
    return &s_ecs_data;
}
