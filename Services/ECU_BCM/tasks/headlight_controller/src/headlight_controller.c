/* No "main.h": a BCM SWC must not depend on the STM32 HAL — it uses BSP/driver
 * wrappers only (vehicle_*). cmsis_os2.h provides the RTOS types it needs. */
#include "cmsis_os2.h"
#include "headlight_controller.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "fim.h"
#include "vehicle_actuators.h"
#include "vehicle_sensors.h"
#include "app_log.h"   /* R6: LOG_DEBUG macro */
#include "databus.h"

static osThreadId_t headlight_task_id = NULL;
static uint8_t last_pressed = 0;
static uint8_t headlight_on = 0;
static uint32_t headlight_stuck_count = 0;
static uint8_t headlight_fault_reported = 0;

osStatus_t headlight_controller_init(void)
{
    last_pressed = vehicle_headlight_button_is_pressed();
    headlight_on = 0;
    headlight_stuck_count = 0;
    headlight_fault_reported = 0;
    vehicle_headlight_set(0);
    vehicle_rear_light_set(0);
    return osOK;
}

osStatus_t headlight_controller_start(void)
{
    if (headlight_task_id != NULL) {
        return osErrorResource;
    }

    const osThreadAttr_t attr = {
        .name = HEADLIGHT_TASK_NAME,
        .stack_size = HEADLIGHT_TASK_STACK_SIZE * 4,
        .priority = HEADLIGHT_TASK_PRIORITY
    };

    headlight_task_id = osThreadNew(BCM_Task_HeadlightController, NULL, &attr);
    if (headlight_task_id != NULL) {
        Scheduler_RegisterTask((TaskHandle_t)headlight_task_id, HEADLIGHT_TASK_PERIOD_MS, HEADLIGHT_TASK_WCET_US);
        return osOK;
    }
    return osError;
}

osStatus_t headlight_controller_stop(void)
{
    if (headlight_task_id == NULL) {
        return osErrorResource;
    }

    if (osThreadTerminate(headlight_task_id) != osOK) {
        return osError;
    }

    headlight_task_id = NULL;
    return osOK;
}

void BCM_Task_HeadlightController(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        WCET_START(TASK_HEADLIGHT);
        uint8_t current_pressed = vehicle_headlight_button_is_pressed();

        if (current_pressed == 1u && last_pressed == 1u) {
            headlight_stuck_count++;
            if ((headlight_stuck_count >= HEADLIGHT_STUCK_FAULT_COUNT) && (headlight_fault_reported == 0u)) {
                Fault_Report(FAULT_HEADLIGHT_BUTTON, FAULT_SEVERITY_WARNING);
                headlight_fault_reported = 1u;
            }
        } else {
            headlight_stuck_count = 0u;
            if (current_pressed == 0u) {
                headlight_fault_reported = 0u;
            }
        }

       /* printf("[HEADLIGHT] current=%u last=%u led=%u\r\n",
               current_pressed,
               last_pressed,
               headlight_on);
 */
        /* FiM: if the BCM domain has been inhibited by a CRITICAL fault, skip
         * actuation entirely — the other ECUs keep running, unaware. */
        if ((last_pressed == 0u) && (current_pressed == 1u)
            && FiM_IsServiceAllowed(FAULT_DOMAIN_BCM)) {
            headlight_on = (uint8_t)!headlight_on;
            LOG_DEBUG("[HEADLIGHT] edge detected -> toggle=%u\r\n", headlight_on);
            vehicle_headlight_set(headlight_on);
            vehicle_rear_light_set(headlight_on);
            signal_value_t sv;
            sv.u8 = headlight_on;
            DataBus_Write(SIGNAL_BCM_HEADLIGHT_STATE, &sv);


            WCET_STOP(TASK_HEADLIGHT);
            osDelay(HEADLIGHT_DEBOUNCE_MS);
            WCET_START(TASK_HEADLIGHT);
        }

        last_pressed = current_pressed;
        WCET_STOP(TASK_HEADLIGHT);
        osDelay(HEADLIGHT_TASK_PERIOD_MS);
    }
}
