/* No "main.h": BCM SWC uses BSP/driver wrappers, not the STM32 HAL. */
#include "cmsis_os2.h"
#include "lighting_controller.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "vehicle_actuators.h"
#include "vehicle_sensors.h"
#include "databus.h"
static osThreadId_t lighting_task_id = NULL;
static uint8_t last_pressed = 0;
static uint8_t lighting_on = 0;

osStatus_t lighting_controller_init(void)
{
    last_pressed = vehicle_lighting_button_is_pressed();
    lighting_on = 0;
    vehicle_interior_light_set(0);
    return osOK;
}

osStatus_t lighting_controller_start(void)
{
    if (lighting_task_id != NULL) {
        return osErrorResource;
    }

    const osThreadAttr_t attr = {
        .name = LIGHTING_TASK_NAME,
        .stack_size = LIGHTING_TASK_STACK_SIZE * 4,
        .priority = LIGHTING_TASK_PRIORITY
    };

    lighting_task_id = osThreadNew(BCM_Task_LightingController, NULL, &attr);
    if (lighting_task_id != NULL) {
        Scheduler_RegisterTask((TaskHandle_t)lighting_task_id, LIGHTING_TASK_PERIOD_MS, LIGHTING_TASK_WCET_US);
        return osOK;
    }
    return osError;
}

osStatus_t lighting_controller_stop(void)
{
    if (lighting_task_id == NULL) {
        return osErrorResource;
    }

    if (osThreadTerminate(lighting_task_id) != osOK) {
        return osError;
    }

    lighting_task_id = NULL;
    return osOK;
}

void BCM_Task_LightingController(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        WCET_START(TASK_LIGHTING);
        uint8_t current_pressed = vehicle_lighting_button_is_pressed();

        if ((last_pressed == 0u) && (current_pressed == 1u)) {
            lighting_on = (uint8_t)!lighting_on;
            vehicle_interior_light_set(lighting_on);
            signal_value_t sv;
            sv.u8 = lighting_on;
            DataBus_Write(SIGNAL_BCM_INTERIOR_LIGHT, &sv);
            WCET_STOP(TASK_LIGHTING);
            osDelay(LIGHTING_DEBOUNCE_MS);
            WCET_START(TASK_LIGHTING);
        }

        last_pressed = current_pressed;
        WCET_STOP(TASK_LIGHTING);
        osDelay(LIGHTING_TASK_PERIOD_MS);
    }
}