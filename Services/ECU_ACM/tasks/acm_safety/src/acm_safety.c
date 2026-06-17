/**
 ******************************************************************************
 * @file    : acm_safety.c
 * @brief   : ACM Safety Task — watchdog logiciel + mode sûr
 * @note    : Conforme R1 — appels HAL remplacés par des appels BSP.
 ******************************************************************************
 */

#include <stdio.h>
#include "acm_safety.h"
#include "../../../src/ecu_acm_internal.h"  /* R2: internal shared state */
#include "app_log.h"                         /* R6: LOG_DEBUG macro */
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "watchdog.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"

/* Relay macros (same as actuators — using BSP) */
#define ACM_AIRBAG_OFF()   BSP_ACM_AirbagRelay_Set(0u)
#define ACM_PRETENS_OFF()  BSP_ACM_PretensionerRelay_Set(0u)

/* Private handle */
static osThreadId_t task_id = NULL;
static int s_wdg_id = WDG_INVALID_ID;   /* Watchdog Manager liveness handle */

/* ── Public API ── */

osStatus_t acm_safety_init(void)
{
    return osOK;
}

osStatus_t acm_safety_start(void)
{
    if (task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name       = ACM_SAFETY_TASK_NAME,
        .stack_size = ACM_SAFETY_TASK_STACK_SIZE * 4u,
        .priority   = ACM_SAFETY_TASK_PRIORITY,
    };
    task_id = osThreadNew(acm_safety_task, NULL, &attr);
    if (task_id == NULL) {
        Fault_Report(FAULT_ACM_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           ACM_SAFETY_TASK_PERIOD_MS,
                           ACM_SAFETY_TASK_WCET_US);
    s_wdg_id = Watchdog_RegisterTask("ACM_Safety");
    return osOK;
}

osStatus_t acm_safety_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void acm_safety_task(void *argument)
{
    (void)argument;
    signal_value_t sv;

    for (;;) {
        WCET_START(TASK_ACM_SAFETY);
        Watchdog_Kick(s_wdg_id);

        uint32_t now  = osKernelGetTickCount();
        uint32_t last = acm_sensor_data.last_update_tick;

        /* Watchdog: sensor heartbeat */
        uint8_t startup_settled = (acm_startup_tick != 0u &&
                                   (now - acm_startup_tick) >= (ACM_STARTUP_DEBOUNCE_MS + 500u))
                                  ? 1u : 0u;
        /* Gate ONLY on airbag_deployed (a terminal post-crash state where sensor
         * silence is expected). Do NOT gate on crash_detected: that flag latches
         * forever, so gating on it would permanently disable the dead-sensor
         * watchdog after the first crash — a hung sensor task would go unnoticed. */
        if (startup_settled
            && ((now - last) > ACM_WATCHDOG_TIMEOUT_MS)
            && !acm_decision_data.airbag_deployed)
        {
            /* Sensor timeout — enter safe mode */
            if (acm_safety_data.system_status != 2u) {
                acm_safety_data.system_status  = 2u;
                acm_safety_data.sensor_failure = 1u;
                LOG_DEBUG("[ACM_SAFETY] Sensor timeout! Entering safe mode. (now=%lu last=%lu)\r\n",
                       (unsigned long)now, (unsigned long)last);
                Fault_Report(FAULT_ACM_SENSOR_TIMEOUT, FAULT_SEVERITY_CRITICAL);

                /* Immediately de-energise actuators */
                ACM_AIRBAG_OFF();
                ACM_PRETENS_OFF();
                BSP_ACM_Buzzer_Set(0u);
            }
        } else {
            if (acm_safety_data.system_status == 2u && !acm_safety_data.sensor_failure) {
                /* Recovery from safe mode */
                acm_safety_data.system_status = acm_decision_data.crash_detected ? 1u : 0u;
            } else if (acm_safety_data.system_status != 2u) {
                acm_safety_data.sensor_failure = 0u;
                acm_safety_data.system_status  =
                    acm_decision_data.crash_detected ? 1u : 0u;
            }
        }

        /* Post-airbag lock */
        if (acm_decision_data.airbag_deployed) {
            if (acm_safety_data.system_status == 0u) {
                acm_safety_data.system_status = 1u;
            }
        }

        acm_safety_data.watchdog_tick = now;

        /* Publish system status on its own u8 signal (was incorrectly written
         * onto the u16 SIGNAL_ACM_THROTTLE_CMD, leaving its high byte garbage). */
        sv.u32 = 0u;
        sv.u8 = acm_safety_data.system_status;
        DataBus_Write(SIGNAL_ACM_SYSTEM_STATUS, &sv);

        WCET_STOP(TASK_ACM_SAFETY);
        osDelay(ACM_CYCLE_SAFETY_MS);
    }
}
