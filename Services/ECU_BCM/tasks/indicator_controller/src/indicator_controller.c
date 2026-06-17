/* No "main.h": BCM SWC uses BSP/driver wrappers, not the STM32 HAL. */
#include "cmsis_os2.h"
#include "indicator_controller.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "vehicle_actuators.h"
#include "vehicle_sensors.h"
#include "databus.h"
static osThreadId_t indicator_task_id = NULL;
static uint8_t last_left = 0;
static uint8_t last_right = 0;
static uint8_t left_enabled = 0;
static uint8_t right_enabled = 0;

osStatus_t indicator_controller_init(void)
{
    last_left = vehicle_indicator_left_button_is_pressed();
    last_right = vehicle_indicator_right_button_is_pressed();
    left_enabled = 0;
    right_enabled = 0;

    vehicle_indicator_left_set(0);
    vehicle_indicator_right_set(0);

    return osOK;
}

osStatus_t indicator_controller_start(void)
{
    if (indicator_task_id != NULL) {
        return osErrorResource;
    }

    const osThreadAttr_t attr = {
        .name = INDICATOR_TASK_NAME,
        .stack_size = INDICATOR_TASK_STACK_SIZE * 4,
        .priority = INDICATOR_TASK_PRIORITY
    };

    indicator_task_id = osThreadNew(BCM_Task_IndicatorController, NULL, &attr);
    if (indicator_task_id != NULL) {
        Scheduler_RegisterTask((TaskHandle_t)indicator_task_id, INDICATOR_TASK_PERIOD_MS, INDICATOR_TASK_WCET_US);
        return osOK;
    }
    return osError;
}

osStatus_t indicator_controller_stop(void)
{
    if (indicator_task_id == NULL) {
        return osErrorResource;
    }

    if (osThreadTerminate(indicator_task_id) != osOK) {
        return osError;
    }

    indicator_task_id = NULL;
    return osOK;
}

void BCM_Task_IndicatorController(void *pvParameters)
{
    (void)pvParameters;
    uint32_t last_blink_tick = osKernelGetTickCount();
    uint8_t blink_state = 0;

    for (;;) {
        WCET_START(TASK_INDICATOR);
        uint8_t current_left = vehicle_indicator_left_button_is_pressed();
        uint8_t current_right = vehicle_indicator_right_button_is_pressed();

        if ((last_left == 0u) && (current_left == 1u)) {
            left_enabled = (uint8_t)!left_enabled;
            WCET_STOP(TASK_INDICATOR);
            osDelay(INDICATOR_DEBOUNCE_MS);
            WCET_START(TASK_INDICATOR);
        }

        if ((last_right == 0u) && (current_right == 1u)) {
            right_enabled = (uint8_t)!right_enabled;
            WCET_STOP(TASK_INDICATOR);
            osDelay(INDICATOR_DEBOUNCE_MS);
            WCET_START(TASK_INDICATOR);
        }

        last_left = current_left;
        last_right = current_right;

        /* Tick-based blink phase: derived from absolute time, so the per-press
         * debounce osDelay() no longer shifts the 500 ms cadence (no jitter). */
        uint32_t now = osKernelGetTickCount();
        if ((now - last_blink_tick) >= INDICATOR_BLINK_HALF_PERIOD_MS) {
            last_blink_tick = now;
            blink_state = (uint8_t)!blink_state;
        }

        vehicle_indicator_left_set((uint8_t)(left_enabled && blink_state));
        vehicle_indicator_right_set((uint8_t)(right_enabled && blink_state));

        uint8_t left_val = (uint8_t)(left_enabled && blink_state);
        uint8_t right_val = (uint8_t)(right_enabled && blink_state);
        signal_value_t sv;
        sv.u8 = left_val;
        DataBus_Write(SIGNAL_BCM_INDICATOR_LEFT, &sv);
        sv.u8 = right_val;
        DataBus_Write(SIGNAL_BCM_INDICATOR_RIGHT, &sv);


        WCET_STOP(TASK_INDICATOR);
        osDelay(INDICATOR_TASK_PERIOD_MS);
    }
}