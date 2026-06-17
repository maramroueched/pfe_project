/**
 ******************************************************************************
 * @file    : acm_actuators.c
 * @brief   : ACM Actuators Task -- Conforme R1 & Mesures WCET
 ******************************************************************************
 */

#include <stdio.h>
#include "acm_actuators.h"
#include "../../../src/ecu_acm_internal.h"  /* R2: internal shared state */
#include "app_log.h"                         /* R6: LOG_DEBUG macro */
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "watchdog.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"

/* Relay macros (active-low airbag, active-high pretensioner) */
#define ACM_AIRBAG_ON()    BSP_ACM_AirbagRelay_Set(1u)
#define ACM_AIRBAG_OFF()   BSP_ACM_AirbagRelay_Set(0u)
#define ACM_PRETENS_ON()   BSP_ACM_PretensionerRelay_Set(1u)
#define ACM_PRETENS_OFF()  BSP_ACM_PretensionerRelay_Set(0u)

/* Private handle */
static osThreadId_t task_id = NULL;
static int s_wdg_id = WDG_INVALID_ID;   /* Watchdog Manager liveness handle */

/* ── Public API ── */

osStatus_t acm_actuators_init(void)
{
    return osOK;
}

osStatus_t acm_actuators_start(void)
{
    if (task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name       = ACM_ACTUATORS_TASK_NAME,
        .stack_size = ACM_ACTUATORS_TASK_STACK_SIZE * 4u,
        .priority   = ACM_ACTUATORS_TASK_PRIORITY,
    };
    task_id = osThreadNew(acm_actuators_task, NULL, &attr);
    if (task_id == NULL) {
        Fault_Report(FAULT_ACM_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           ACM_ACTUATORS_TASK_PERIOD_MS,
                           ACM_ACTUATORS_TASK_WCET_US);
    s_wdg_id = Watchdog_RegisterTask("ACM_Actuators");
    return osOK;
}

osStatus_t acm_actuators_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    /* Safe state before stopping */
    ACM_AIRBAG_OFF();
    ACM_PRETENS_OFF();
    BSP_ACM_Buzzer_Set(0u);
    BSP_ACM_LED_Crash_Set(0u);
    BSP_ACM_LED_Airbag_Set(0u);
    BSP_ACM_LED_Piezo_Set(0u);
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void acm_actuators_task(void *argument)
{
    (void)argument;
    signal_value_t sv;

    for (;;) {
        WCET_START(TASK_ACM_ACTUATORS);
        Watchdog_Kick(s_wdg_id);

        uint8_t safe_mode = acm_safety_data.system_status;

        /* Safe-mode override: de-energise everything */
        if (safe_mode == 2u) {
            if (!acm_decision_data.airbag_deployed) {
                ACM_AIRBAG_OFF();
            }
            ACM_PRETENS_OFF();
            BSP_ACM_Buzzer_Set(0u);
            BSP_ACM_LED_Nominal_Set(0u);
            BSP_ACM_LED_Crash_Set(1u);
            BSP_ACM_LED_Airbag_Set(0u);
            BSP_ACM_LED_Piezo_Set(0u);
            WCET_STOP(TASK_ACM_ACTUATORS);
            osDelay(ACM_CYCLE_ACTUATORS_MS);
            continue;
        }

        /* Relais airbag */
        {
            static uint8_t s_last_want = 0xFF;
            static uint8_t s_last_pc3  = 0xFF;
            uint8_t want_on = (acm_decision_data.airbag_deployed ||
                               acm_decision_data.cmd_airbag) ? 1u : 0u;
            if (want_on != s_last_want) {
                LOG_DEBUG("[ACM_ACTUATORS_DEBUG] RELAY intent -> %s (cmd=%u deployed=%u)\r\n",
                       want_on ? "ON" : "OFF",
                       (unsigned)acm_decision_data.cmd_airbag,
                       (unsigned)acm_decision_data.airbag_deployed);
                s_last_want = want_on;
            }
            if (want_on) {
                ACM_AIRBAG_ON();
            } else {
                ACM_AIRBAG_OFF();
            }
            /* Read back GPIO to detect any external override */
            uint8_t pc3 = BSP_ACM_AirbagRelay_Get();
            if (pc3 != s_last_pc3) {
                LOG_DEBUG("[ACM_ACTUATORS_DEBUG] PC3 is now %u (%s) want=%u\r\n",
                       pc3,
                       pc3 ? "SET=relay_ON(active)" : "RESET=relay_OFF(open)",
                       want_on);
                s_last_pc3 = pc3;
            }
        }

        /* Relais pretensionneur */
        if (acm_decision_data.cmd_pretensioner) {
            ACM_PRETENS_ON();
        } else {
            ACM_PRETENS_OFF();
        }

        /* Buzzer */
        if (acm_decision_data.cmd_buzzer) {
            BSP_ACM_Buzzer_Set(1u);
        } else {
            BSP_ACM_Buzzer_Set(0u);
        }

        /* LED rouge crash */
        if (acm_decision_data.cmd_led_crash) {
            BSP_ACM_LED_Crash_Set(1u);
        } else {
            BSP_ACM_LED_Crash_Set(0u);
        }

        /* LED airbag */
        if (acm_decision_data.cmd_led_airbag || acm_decision_data.airbag_deployed) {
            BSP_ACM_LED_Airbag_Set(1u);
        } else {
            BSP_ACM_LED_Airbag_Set(0u);
        }

        /* LED piezo */
        if (acm_decision_data.cmd_led_piezo) {
            BSP_ACM_LED_Piezo_Set(1u);
        } else {
            BSP_ACM_LED_Piezo_Set(0u);
        }

        /* LED nominale (verte) */
        if (!acm_decision_data.crash_detected &&
            !acm_decision_data.lateral_impact &&
            !acm_decision_data.cmd_led_crash) {
            BSP_ACM_LED_Nominal_Set(1u);
        } else {
            BSP_ACM_LED_Nominal_Set(0u);
        }

        /* Read DataBus for external monitoring (optional) */
        if (DataBus_Read(SIGNAL_ACM_CRASH_DETECTED, &sv) == DATABUS_OK) {
            (void)sv;
        }

        WCET_STOP(TASK_ACM_ACTUATORS);
        osDelay(ACM_CYCLE_ACTUATORS_MS);
    }
}