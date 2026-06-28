
/**
 ******************************************************************************
 * @file    : acm_decision.c
 * @brief   : ACM Decision Task -- crash detection, airbag logic, seatbelt alert
 * @note    : Conforme R1 — appels HAL remplacés par des appels BSP.
 ******************************************************************************
 */

#include <stdio.h>
#include "acm_decision.h"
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

/* Private state variables */
static uint8_t  s_crash_validation_count = 0u;
static uint8_t  s_severe_validation_count = 0u; /* consecutive severe-crash cycles */
static uint32_t s_last_severe_tick        = 0u;
static uint32_t s_last_crash_tick        = 0u;
static uint32_t s_last_piezo_shock_tick  = 0u;
static uint32_t s_led_crash_off_tick     = 0u;
static uint32_t s_led_piezo_off_tick     = 0u;
static uint32_t s_pretensioner_start_tick = 0u;
static uint32_t s_buzzer_toggle_tick      = 0u;
static uint8_t  s_buzzer_state            = 0u;
static uint8_t  s_piezo_seq_active  = 0u;
static uint8_t  s_crash_seq_active  = 0u;
static uint8_t  s_airbag_fired = 0u;
static uint32_t s_airbag_fired_tick = 0u;
static uint8_t  s_debounce_expired_logged = 0u;

/* Helpers */

/** Active relais pretensionneur (ACTIVE HIGH) */
static inline void activate_pretensioner(void)
{
    BSP_ACM_PretensionerRelay_Set(1u);
    acm_decision_data.cmd_pretensioner     = 1u;
    acm_decision_data.pretensioner_activated = 1u;
}

/** Active relais airbag (ACTIVE LOW) + LED airbag */
static inline void activate_airbag(void)
{
    if (s_airbag_fired) return;
    BSP_ACM_AirbagRelay_Set(1u); /* closed / deploy */
    BSP_ACM_LED_Airbag_Set(1u);
    acm_decision_data.cmd_airbag      = 1u;
    acm_decision_data.cmd_led_airbag  = 1u;
    acm_decision_data.airbag_deployed = 1u;
    s_airbag_fired      = 1u;
    s_airbag_fired_tick = osKernelGetTickCount();
    LOG_DEBUG("[ACM_DECISION] AIRBAG DEPLOYED!\r\n");
}

/** Buzzer ON */
static inline void buzzer_on(void)
{
    BSP_ACM_Buzzer_Set(1u);
    acm_decision_data.cmd_buzzer = 1u;
    s_buzzer_state = 1u;
}

/** Buzzer OFF */
static inline void buzzer_off(void)
{
    BSP_ACM_Buzzer_Set(0u);
    acm_decision_data.cmd_buzzer = 0u;
    s_buzzer_state = 0u;
}

/** LED crash ON + LED nominale OFF */
static inline void activate_crash_led(uint32_t now)
{
    BSP_ACM_LED_Crash_Set(1u);
    BSP_ACM_LED_Nominal_Set(0u);
    acm_decision_data.cmd_led_crash = 1u;
    s_led_crash_off_tick = now; /* Refresh timestamp */
}

/* Public API */

osStatus_t acm_decision_init(void)
{
    return osOK;
}

osStatus_t acm_decision_start(void)
{
    if (task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name       = ACM_DECISION_TASK_NAME,
        .stack_size = ACM_DECISION_TASK_STACK_SIZE * 4u,
        .priority   = ACM_DECISION_TASK_PRIORITY,
    };
    task_id = osThreadNew(acm_decision_task, NULL, &attr);
    if (task_id == NULL) {
        Fault_Report(FAULT_ACM_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           ACM_DECISION_TASK_PERIOD_MS,
                           ACM_DECISION_TASK_WCET_US);
    s_wdg_id = Watchdog_RegisterTask("ACM_Decision");
    return osOK;
}

osStatus_t acm_decision_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void acm_decision_task(void *argument)
{
    (void)argument;
    signal_value_t sv;

    for (;;) {
        WCET_START(TASK_ACM_DECISION);
        Watchdog_Kick(s_wdg_id);

        uint32_t now = osKernelGetTickCount();

        /* Throttle the per-cycle diagnostic logs. When acc stays high (e.g.
         * airbag latched), the 3 prints/cycle below flood the UART (~21 ms at
         * 115200 baud) and blow ACM_Decision's 20 ms period -> missed deadline.
         * Emit them at most once per second. */
        static uint32_t s_last_diag_tick = 0u;
        uint8_t diag_due = ((now - s_last_diag_tick) >= 1000u) ? 1u : 0u;

        /* Startup debounce */
        float acc_magnitude_delta = acm_sensor_data.acc_magnitude - ACM_GRAVITY_MS2;
        uint8_t severe_crash_bypass = (acc_magnitude_delta >= 1.0f) ? 1u : 0u;

        if (acc_magnitude_delta > 2.0f && diag_due) {
            LOG_DEBUG("[ACM_DECISION_DEBUG] delta=%.2f bypass=%u tick=%lu now=%lu elapsed=%lu\r\n",
                   (double)acc_magnitude_delta,
                   (unsigned)severe_crash_bypass,
                   (unsigned long)acm_startup_tick,
                   (unsigned long)now,
                   (unsigned long)(now - acm_startup_tick));
        }
        
        /* While the sensor probe is still running, acm_startup_tick is 0. Treat
         * that as "0 ms elapsed" (debounce ACTIVE) — NOT as a huge elapsed time,
         * which previously let full crash logic run before the sensors were up.
         * Matches how acm_safety treats the ==0 case. */
        uint32_t elapsed_since_start = (acm_startup_tick == 0u)
                                       ? 0u
                                       : (now - acm_startup_tick);

        uint8_t debounce_active = 0u;
        if (elapsed_since_start < ACM_STARTUP_DEBOUNCE_MS) {
            if (!severe_crash_bypass) {
                debounce_active = 1u;
            }
        } else if (!s_debounce_expired_logged) {
            s_debounce_expired_logged = 1u;
            LOG_DEBUG("[ACM_DECISION] Startup debounce EXPIRED (elapsed=%lu ms startup_tick=%lu)\r\n",
                   (unsigned long)elapsed_since_start,
                   (unsigned long)acm_startup_tick);
        }
        
        if (severe_crash_bypass && (now - acm_startup_tick) < ACM_STARTUP_DEBOUNCE_MS) {
            LOG_DEBUG("[ACM_DECISION] SEVERE CRASH BYPASS: magnitude=%u during debounce\r\n",
                   (unsigned)(acm_sensor_data.acc_magnitude * 100));
        }

        /* 1. Occupation siege */
        if (!acm_sensor_data.seat_occupied) {
            s_crash_validation_count = 0u;
        }

        /* 2. Choc lateral */
        if (acm_sensor_data.piezo_shock_detected && !debounce_active) {
            s_last_piezo_shock_tick = now;
        }

        uint8_t piezo_active = (!debounce_active &&
                                (now - s_last_piezo_shock_tick) < ACM_PIEZO_SHOCK_HOLD_MS)
                               ? 1u : 0u;

        if (piezo_active) {
            acm_decision_data.lateral_impact = 1u;
            acm_decision_data.cmd_led_piezo  = 1u;
            s_led_piezo_off_tick = now;
            BSP_ACM_LED_Piezo_Set(1u);
            activate_crash_led(now);

            if (!s_piezo_seq_active && !s_airbag_fired && acm_sensor_data.seat_occupied) {
                s_piezo_seq_active      = 1u;
                s_pretensioner_start_tick = now;
                s_buzzer_toggle_tick    = now;
                activate_pretensioner();
                buzzer_on();
#if !MEASURE_QUIET
                LOG_DEBUG("[ACM_DECISION] Lateral impact! Sequence started.\r\n");
#endif
            }
        } else {
            uint8_t led_piezo_still_active =
                (acm_decision_data.cmd_led_piezo &&
                 (now - s_led_piezo_off_tick) < ACM_PIEZO_SHOCK_HOLD_MS) ? 1u : 0u;

            if (led_piezo_still_active) {
                acm_decision_data.lateral_impact = 1u;
                BSP_ACM_LED_Piezo_Set(1u);
            } else {
                acm_decision_data.lateral_impact = 0u;
                acm_decision_data.cmd_led_piezo  = 0u;
                BSP_ACM_LED_Piezo_Set(0u);
                s_piezo_seq_active = 0u;
            }
        }

        /* 3. Detection crash frontal */
        float acc_delta = acm_sensor_data.acc_magnitude - ACM_GRAVITY_MS2;
        float acc_check = (acc_delta > 0.0f) ? acc_delta : 0.0f;

        uint8_t sensor_ok_crash = (acm_safety_data.mpu6050_ok || 
                                    (acm_sensor_data.acc_magnitude > 1.0f));

        if (acc_check >= 0.5f) {
            if (!sensor_ok_crash) {
                LOG_DEBUG("[ACM_DECISION_DIAG] CRASH SIGNAL BUT NO SENSOR DATA: acc_check=%.2f debounce=%u\r\n",
                       (double)acc_check, (unsigned)debounce_active);
            } else if (debounce_active) {
                LOG_DEBUG("[ACM_DECISION_DIAG] CRASH SIGNAL BUT DEBOUNCE ACTIVE: acc_check=%.2f\r\n",
                       (double)acc_check);
            }
        }

        if (acc_check >= ACM_CRASH_THRESHOLD_MS2
            && !debounce_active
            && sensor_ok_crash) {
            if ((now - s_last_crash_tick) < ACM_CRASH_RETRIGGER_WINDOW_MS) {
                s_crash_validation_count++;
            } else {
                s_crash_validation_count = 1u;
            }
            s_last_crash_tick = now;

            if (s_crash_validation_count >= ACM_CRASH_VALIDATION_COUNT) {
                if (!acm_decision_data.crash_detected) {
                    acm_decision_data.crash_detected       = 1u;
                    acm_decision_data.crash_validation_count = s_crash_validation_count;
                    acm_decision_data.crash_timestamp      = now;
                    acm_decision_data.airbag_armed         = 1u;
                    activate_crash_led(now);
                    LOG_DEBUG("[ACM_DECISION] CRASH DETECTED! acc_mag=%.2f acc_filt=%.2f\r\n",
                           (double)acm_sensor_data.acc_magnitude,
                           (double)acm_sensor_data.acc_filtered);
                }
            }
        } else {
            s_crash_validation_count = 0u;
        }

        /* 3A. Crash severe — deploys the airbag (irreversible), so this path is
         * hardened against transients:
         *  - read magnitude+filtered together under a critical section so the two
         *    fields are a coherent sample (the sensor task may preempt between
         *    reads otherwise);
         *  - gate on the IIR-FILTERED magnitude, not max(raw,filtered) — using the
         *    raw max let a single noise spike bypass the filter that exists to
         *    reject exactly that;
         *  - require ACM_CRASH_VALIDATION_COUNT consecutive cycles (see below)
         *    before firing, like the frontal-crash path. */
        float severe_mag, severe_filt;
        taskENTER_CRITICAL();
        severe_mag  = acm_sensor_data.acc_magnitude;
        severe_filt = acm_sensor_data.acc_filtered;
        taskEXIT_CRITICAL();
        (void)severe_mag;
        float acc_severe = severe_filt - ACM_GRAVITY_MS2;
 
        if (acc_severe >= 1.0f && diag_due) {
            LOG_DEBUG("[ACM_DECISION_DIAG] acc_severe=%.2f thr=%.2f debounce=%u airbag_fired=%u mpu_ok=%u last_mag=%.2f\r\n",
                   (double)acc_severe,
                   (double)ACM_SEVERE_CRASH_THRESHOLD_MS2,
                   (unsigned)debounce_active,
                   (unsigned)s_airbag_fired,
                   (unsigned)acm_safety_data.mpu6050_ok,
                   (double)acm_sensor_data.acc_magnitude);
        }

        uint8_t sensor_reliable = (acm_safety_data.mpu6050_ok ||
                                   (acm_sensor_data.acc_magnitude > 1.0f));

        /* Any sub-threshold cycle clears the streak: deploy needs N CONSECUTIVE
         * cycles above the severe threshold, so a lone spike cannot fire. */
        if (acc_severe < ACM_SEVERE_CRASH_THRESHOLD_MS2) {
            s_severe_validation_count = 0u;
        }

        if (acc_severe >= ACM_SEVERE_CRASH_THRESHOLD_MS2 && !debounce_active && !s_airbag_fired
    && sensor_reliable && acm_sensor_data.seat_occupied) {
            /* Accumulate consecutive severe cycles; reset if the gap is too long. */
            if ((now - s_last_severe_tick) < ACM_CRASH_RETRIGGER_WINDOW_MS) {
                s_severe_validation_count++;
            } else {
                s_severe_validation_count = 1u;
            }
            s_last_severe_tick = now;

            if (s_severe_validation_count >= ACM_CRASH_VALIDATION_COUNT) {
                activate_crash_led(now);
                BSP_ACM_LED_Crash_Set(1u);
                activate_airbag();
                LOG_DEBUG("[ACM_DECISION] SEVERE CRASH validated (%u cycles)! acc_filt=%.2f -- Airbag deploy!\r\n",
                       (unsigned)s_severe_validation_count,
                       (double)severe_filt);
            }
        } else if (acc_severe >= ACM_SEVERE_CRASH_THRESHOLD_MS2 && diag_due) {
            LOG_DEBUG("[ACM_DECISION] SEVERE CRASH DETECTED BUT BLOCKED: "
                   "acc_severe=%.2f debounce=%u airbag_fired=%u sensor_reliable=%u mpu_ok=%u\r\n",
                   (double)acc_severe,
                   (unsigned)debounce_active,
                   (unsigned)s_airbag_fired,
                   (unsigned)sensor_reliable,
                   (unsigned)acm_safety_data.mpu6050_ok);
        }

        /* Advance the diagnostic-log throttle window once per second. */
        if (diag_due) {
            s_last_diag_tick = now;
        }

        /* 3B. LED nominale */
        uint8_t led_crash_still_active =
            (acm_decision_data.cmd_led_crash &&
             (now - s_led_crash_off_tick) < ACM_LED_CRASH_HOLD_MS) ? 1u : 0u;

        if (acm_decision_data.crash_detected || led_crash_still_active) {
            BSP_ACM_LED_Nominal_Set(0u);
        } else {
            acm_decision_data.cmd_led_crash = 0u;
            BSP_ACM_LED_Crash_Set(0u);
            BSP_ACM_LED_Nominal_Set(1u);
        }

        /* 4. Sequence pretensionneur & airbag */
        uint8_t sequence_trigger = (acm_decision_data.crash_detected && !s_airbag_fired) ||
                                   (s_piezo_seq_active && !s_airbag_fired);

        if (sequence_trigger) {
            activate_pretensioner();

            if (!s_crash_seq_active && acm_decision_data.crash_detected) {
                s_crash_seq_active        = 1u;
                s_pretensioner_start_tick = now;
                s_buzzer_toggle_tick      = now;
                buzzer_on();
            }

            uint32_t elapsed = now - s_pretensioner_start_tick;

            if (elapsed < ACM_PRETENSIONER_TO_AIRBAG_MS) {
                if ((now - s_buzzer_toggle_tick) >= ACM_BUZZER_TOGGLE_MS) {
                    if (s_buzzer_state) {
                        buzzer_off();
                    } else {
                        buzzer_on();
                    }
                    s_buzzer_toggle_tick = now;
                }
            } else {
                if (!s_airbag_fired) {
                    buzzer_off();
                    activate_airbag();
                }
            }
        } else {
            if (!acm_decision_data.crash_detected) {
                s_crash_seq_active = 0u;
            }
        }

        /* 5. Alerte ceinture */
        if (acm_sensor_data.seat_occupied && !acm_sensor_data.seatbelt_attached) {
            acm_decision_data.seatbelt_warning = 1u;
            if (!sequence_trigger) {
                BSP_ACM_Buzzer_Set(1u);
                acm_decision_data.cmd_buzzer = 1u;
            }
        } else {
            acm_decision_data.seatbelt_warning = 0u;
            if (!sequence_trigger) {
                buzzer_off();
            }
        }

        /* 6. Databus write */
        sv.u8 = acm_decision_data.crash_detected;
        DataBus_Write(SIGNAL_ACM_CRASH_DETECTED, &sv);

        sv.u8 = acm_decision_data.airbag_deployed;
        DataBus_Write(SIGNAL_ACM_AIRBAG_DEPLOYED, &sv);

        sv.u8 = acm_decision_data.seatbelt_warning;
        DataBus_Write(SIGNAL_ACM_SEATBELT_WARN, &sv);

        WCET_STOP(TASK_ACM_DECISION);
        osDelay(ACM_CYCLE_DECISION_MS);
    }
}