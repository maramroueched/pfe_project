/**
 ******************************************************************************
 * @file    : acm_sensors.c
 * @brief   : ACM Sensors Task — Conforme R1 & Mesures WCET
 ******************************************************************************
 */

#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include "acm_sensors.h"
#include "../../../src/ecu_acm_internal.h"  /* R2: internal shared state */
#include "app_log.h"                         /* R6: LOG_DEBUG macro */
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "watchdog.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"

/* Private handle */
static osThreadId_t task_id = NULL;
static int s_wdg_id = WDG_INVALID_ID;   /* Watchdog Manager liveness handle */

/* One-shot accelerometer probe thread; NULL once the probe has finished. */
static osThreadId_t probe_task_id = NULL;

/* IIR filter state */
static float    s_last_filtered_acc  = 0.0f;
#if ACM_MPU6050_PRESENT
/* Consecutive I2C failure counter */
static uint8_t  s_mpu6050_fail_count = 0u;
/* Recovery retry timestamp */
static uint32_t s_mpu6050_retry_tick = 0u;
#endif
#define ACM_MPU6050_RETRY_MS  2000u   /* Retry re-probe every 2 seconds in degraded mode */

/* Sentinel: a 12-bit ADC never produces 0xFFFF, so it unambiguously flags a
 * failed read (mutex timeout) — distinct from a genuine 0 reading. */
#define ACM_ADC_INVALID  0xFFFFu

/* ── ADC helper: single-sample read (polling, no average — pour piézo) ── */
static uint16_t acm_adc_read_single(void)
{
    if (osMutexAcquire(g_acm_mutex_adc, 200u) != osOK) {
        return ACM_ADC_INVALID;
    }
    uint16_t val = BSP_ACM_ADC_ReadPiezo();
    osMutexRelease(g_acm_mutex_adc);
    return val;
}

/* ── ADC helper: multi-sample average (polling with mutex) ── */
static uint16_t acm_adc_read_avg(void)
{
    if (osMutexAcquire(g_acm_mutex_adc, 200u) != osOK) {
        LOG_DEBUG("[ACM_ADC] Failed to acquire ADC mutex\r\n");
        return ACM_ADC_INVALID;
    }
    uint16_t val = BSP_ACM_ADC_ReadFSR();
    osMutexRelease(g_acm_mutex_adc);
    return val;
}

/* ── I2C helper: read 6-axis accelerometer raw data + IIR filter ── */
static void acm_read_accelerometer(void)
{
#if !ACM_MPU6050_PRESENT
    /* Accelerometer disabled (absent/faulty wiring): constant 1g model, NO I2C.
     * Keeps ACM_Sensors from blocking on an I2C timeout so WCET stays stable. */
    acm_sensor_data.acc_x = 0.0f;
    acm_sensor_data.acc_y = 0.0f;
    acm_sensor_data.acc_z = 9.81f;
    acm_sensor_data.acc_magnitude = 9.81f;
    acm_sensor_data.acc_filtered  = 9.81f;
    s_last_filtered_acc           = 9.81f;
    return;
#else
    float ax = 0.0f, ay = 0.0f, az = 0.0f;
    uint8_t read_ok = 0u;

    /* Initial probe still running in its own thread — don't touch I2C2
     * concurrently. Output the constant 1g model until it completes. */
    if (probe_task_id != NULL) {
        acm_sensor_data.acc_x = 0.0f;
        acm_sensor_data.acc_y = 0.0f;
        acm_sensor_data.acc_z = 9.81f;
        acm_sensor_data.acc_magnitude = 9.81f;
        acm_sensor_data.acc_filtered  = 9.81f;
        s_last_filtered_acc           = 9.81f;
        return;
    }

    if (!acm_safety_data.mpu6050_ok) {
        uint32_t now_retry = osKernelGetTickCount();

        /* Periodic recovery attempt */
        if ((now_retry - s_mpu6050_retry_tick) >= ACM_MPU6050_RETRY_MS) {
            s_mpu6050_retry_tick = now_retry;

            if (BSP_ACM_MPU6050_Init()) {
                acm_safety_data.mpu6050_ok = 1u;
                s_mpu6050_fail_count = 0u;
                LOG_DEBUG("[ACM_SENSORS] MPU6050 recovered from degraded mode!\r\n");
            } else {
                LOG_DEBUG("[ACM_SENSORS] MPU6050 still unavailable, retrying in %ums\r\n",
                       ACM_MPU6050_RETRY_MS);
            }
        }

        if (!acm_safety_data.mpu6050_ok) {
            acm_sensor_data.acc_x = 0.0f;
            acm_sensor_data.acc_y = 0.0f;
            acm_sensor_data.acc_z = 9.81f;
            acm_sensor_data.acc_magnitude = 9.81f;
            acm_sensor_data.acc_filtered =
                ACM_ACC_FILTER_ALPHA * acm_sensor_data.acc_magnitude +
                (1.0f - ACM_ACC_FILTER_ALPHA) * s_last_filtered_acc;
            s_last_filtered_acc = acm_sensor_data.acc_filtered;
            return;
        }
    }

    if (osMutexAcquire(g_acm_mutex_i2c, 50u) != osOK) {
        acm_sensor_data.acc_x = acm_sensor_data.acc_y = acm_sensor_data.acc_z = 0.0f;
        acm_sensor_data.acc_magnitude = 0.0f;
        Fault_Report(FAULT_ACM_MUTEX_TIMEOUT, FAULT_SEVERITY_WARNING);
        return;
    }

    read_ok = BSP_ACM_MPU6050_Read(&ax, &ay, &az);
    osMutexRelease(g_acm_mutex_i2c);

    if (read_ok) {
        acm_sensor_data.acc_x = ax;
        acm_sensor_data.acc_y = ay;
        acm_sensor_data.acc_z = az;
        acm_sensor_data.acc_magnitude = sqrtf(ax * ax + ay * ay + az * az);
        s_mpu6050_fail_count = 0u;
        acm_safety_data.mpu6050_ok = 1u;
    } else {
        s_mpu6050_fail_count++;
        if (s_mpu6050_fail_count >= ACM_MPU6050_MAX_FAILS) {
            if (acm_safety_data.mpu6050_ok == 1u) {
                LOG_DEBUG("[ACM_SENSORS] MPU6050 DISABLED: %u consecutive failures\r\n",
                       (unsigned)s_mpu6050_fail_count);
            }
            acm_safety_data.mpu6050_ok = 0u;
            Fault_Report(FAULT_ACM_MPU6050_FAIL, FAULT_SEVERITY_WARNING);
            s_mpu6050_fail_count = 0u;
        }
    }

    acm_sensor_data.acc_filtered =
        ACM_ACC_FILTER_ALPHA * acm_sensor_data.acc_magnitude +
        (1.0f - ACM_ACC_FILTER_ALPHA) * s_last_filtered_acc;
    s_last_filtered_acc = acm_sensor_data.acc_filtered;
#endif /* ACM_MPU6050_PRESENT */
}

/* ── Piezo: single read, delta detection, peak-hold 95 % decay ── */
static void acm_read_piezo(void)
{
    static uint16_t last_raw   = 0u;
    static uint32_t last_shock_tick = 0u;

    uint16_t raw = acm_adc_read_single();
    if (raw == ACM_ADC_INVALID) {
        /* Read failed (bus contention): keep last state, do NOT fabricate a
         * delta that could falsely trigger or clear a shock. */
        return;
    }

    int16_t delta = (int16_t)raw - (int16_t)last_raw;
    acm_sensor_data.piezo_delta = delta;

    uint32_t now = osKernelGetTickCount();

    if (abs((int)delta) > ACM_PIEZO_DELTA_THRESHOLD) {
        acm_sensor_data.piezo_shock_detected = 1u;
        last_shock_tick = now;
    } else {
        if ((now - last_shock_tick) >= ACM_PIEZO_SHOCK_HOLD_MS) {
            acm_sensor_data.piezo_shock_detected = 0u;
        }
    }

    last_raw = raw;

    if (raw > acm_sensor_data.piezo_value) {
        acm_sensor_data.piezo_value = raw;
    } else {
        acm_sensor_data.piezo_value = (uint16_t)(0.95f * (float)acm_sensor_data.piezo_value);
    }
}

/* ── Hardware probe: detect + init the MPU6050. Heavy ~250 ms cost
 *    (bus recovery HAL_Delay + I2C scan timeouts).
 *    IMPORTANT: must run POST-kernel. HAL_Delay/I2C between osKernelInitialize()
 *    and osKernelStart() deadlocks this board — the HAL tick (TIM1) is frozen
 *    in that window so HAL_Delay never returns (same reason MX_I2C1_Init is
 *    deferred, see main.c). ── */
static void acm_hw_probe(void)
{
#if !ACM_MPU6050_PRESENT
    acm_safety_data.mpu6050_ok = 0u;
    LOG_DEBUG("[ACM] MPU6050 disabled (ACM_MPU6050_PRESENT=0) - constant accel model\r\n");
#else
    /* Reset I2C and probe MPU6050 */
    BSP_ACM_I2C_BusRecovery();
    if (BSP_ACM_MPU6050_Init()) {
        acm_safety_data.mpu6050_ok = 1u;
        LOG_DEBUG("[ACM] MPU6050 OK after probe\r\n");
    } else {
        acm_safety_data.mpu6050_ok = 0u;
        LOG_DEBUG("[ACM] MPU6050 probe failed\r\n");
    }
#endif /* ACM_MPU6050_PRESENT */
}

/* ── One-shot probe thread: runs the heavy probe POST-kernel but at LOW
 *    priority, so its ~250 ms blocking cost is preempted by the ACM real-time
 *    tasks (ACM_Actuators @ 10 ms no longer misses its first deadline).
 *    Not registered with the scheduler — it self-terminates after the probe,
 *    so it does not affect the steady-state task set / WCET analysis. ── */
static void acm_probe_task(void *argument)
{
    (void)argument;

    acm_hw_probe();

    /* Startup-debounce anchor: stamp AFTER the probe so the 50 ms blind window
     * covers the first real readings. Force >= 1 so the decision task never
     * hits the special "== 0" case that defeats the debounce. */
    acm_startup_tick = osKernelGetTickCount();
    if (acm_startup_tick == 0u) {
        acm_startup_tick = 1u;
    }
    LOG_DEBUG("[ACM] DEBUG: acm_startup_tick SET to %lu (after probe)\r\n",
              (unsigned long)acm_startup_tick);

    probe_task_id = NULL;   /* release the I2C guard in acm_read_accelerometer */
    osThreadExit();         /* one-shot: terminate self, frees stack/TCB */
}

/* ── Public API ── */

osStatus_t acm_sensors_init(void)
{
    return osOK;
}

osStatus_t acm_sensors_start(void)
{
    if (task_id != NULL) return osErrorResource;

    /* Spawn the accelerometer probe in its OWN low-priority one-shot thread.
     * I2C cannot run before osKernelStart() on this board (HAL tick frozen ->
     * deadlock), so the probe must be post-kernel; low priority keeps its
     * ~250 ms blocking cost from starving the ACM real-time tasks. The thread
     * is created here (pre-kernel) but only executes once the scheduler runs. */
    const osThreadAttr_t probe_attr = {
        .name       = "ACM_Probe",
        .stack_size = ACM_SENSORS_TASK_STACK_SIZE * 4u,
        .priority   = osPriorityLow,
    };
    probe_task_id = osThreadNew(acm_probe_task, NULL, &probe_attr);
    if (probe_task_id == NULL) {
        /* Could not spawn the probe thread: fall back to an inline probe on
         * the first sensors cycle (costs one startup deadline miss). */
        LOG_DEBUG("[ACM] WARN: probe thread create failed, will probe inline\r\n");
    }

    const osThreadAttr_t attr = {
        .name       = ACM_SENSORS_TASK_NAME,
        .stack_size = ACM_SENSORS_TASK_STACK_SIZE * 4u,
        .priority   = ACM_SENSORS_TASK_PRIORITY,
    };
    task_id = osThreadNew(acm_sensors_task, NULL, &attr);
    if (task_id == NULL) {
        Fault_Report(FAULT_ACM_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           ACM_SENSORS_TASK_PERIOD_MS,
                           ACM_SENSORS_TASK_WCET_US);
    s_wdg_id = Watchdog_RegisterTask("ACM_Sensors");
    return osOK;
}

osStatus_t acm_sensors_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void acm_sensors_task(void *argument)
{
    (void)argument;

    static uint8_t old_attached = 0u;
    static uint8_t seatbelt_toggle  = 1u;
    signal_value_t sv;

    for (;;) {
        WCET_START(TASK_ACM_SENSORS);
        Watchdog_Kick(s_wdg_id);

        /* 1. Accel read */
        acm_read_accelerometer();

        /* 2. FSR read — on a failed read keep the previous value (don't flip
         * occupancy from a spurious 0). */
        uint16_t fsr = acm_adc_read_avg();
        if (fsr != ACM_ADC_INVALID) {
            acm_sensor_data.fsr_value     = fsr;
            acm_sensor_data.seat_occupied = (fsr > ACM_FSR_THRESHOLD) ? 1u : 0u;
        } else {
            fsr = acm_sensor_data.fsr_value;   /* reuse last good for the DataBus publish */
        }

        /* 3. Piézo read */
        acm_read_piezo();

        /* 4. Seatbelt toggle switch */
        uint8_t cur_attached = BSP_ACM_Seatbelt_IsAttached();
        if ((old_attached == 0u) && (cur_attached == 1u)) {
            seatbelt_toggle = (seatbelt_toggle == 0u) ? 1u : 0u;
            acm_sensor_data.seatbelt_attached = seatbelt_toggle;
            osDelay(ACM_SEATBELT_DEBOUNCE_MS); /* R3: was osDelay(50u) */
        }
        old_attached = cur_attached;

        /* 5. Watchdog tick */
        acm_sensor_data.last_update_tick = osKernelGetTickCount();

        /* 6. Databus write */
        sv.u16 = fsr;
        DataBus_Write(SIGNAL_ACM_FSR_VALUE, &sv);

        sv.u8 = acm_sensor_data.seat_occupied;
        DataBus_Write(SIGNAL_ACM_SEAT_OCCUPIED, &sv);

        /* Log */
        static uint32_t last_print = 0;
        uint32_t now = osKernelGetTickCount();
        if (now - last_print > 2000u) {
            LOG_DEBUG("[ACM_SENSORS] FSR:%u Piezo:%u delta:%d shock:%u "
                   "acc[x:%.2f y:%.2f z:%.2f] acc_mag:%.2f acc_filt:%.2f seatbelt:%u\r\n",
                   acm_sensor_data.fsr_value,
                   acm_sensor_data.piezo_value,
                   acm_sensor_data.piezo_delta,
                   acm_sensor_data.piezo_shock_detected,
                   (double)acm_sensor_data.acc_x,
                   (double)acm_sensor_data.acc_y,
                   (double)acm_sensor_data.acc_z,
                   (double)acm_sensor_data.acc_magnitude,
                   (double)acm_sensor_data.acc_filtered,
                   acm_sensor_data.seatbelt_attached);
            last_print = now;
        }

        WCET_STOP(TASK_ACM_SENSORS);
        osDelay(ACM_CYCLE_SENSORS_MS);
    }
}
