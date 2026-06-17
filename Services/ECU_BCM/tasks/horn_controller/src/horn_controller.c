/* No "main.h": BCM SWC uses BSP/driver wrappers, not the STM32 HAL. */
#include "cmsis_os2.h"
#include "horn_controller.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "vehicle_actuators.h"
#include "vehicle_sensors.h"
#include "databus.h"
static osThreadId_t horn_task_id = NULL;

osStatus_t horn_controller_init(void)
{
    vehicle_buzzer_set(0);
    return osOK;
}

osStatus_t horn_controller_start(void)
{
    if (horn_task_id != NULL) {
        return osErrorResource;
    }

    const osThreadAttr_t attr = {
        .name = HORN_TASK_NAME,
        .stack_size = HORN_TASK_STACK_SIZE * 4,
        .priority = HORN_TASK_PRIORITY
    };

    horn_task_id = osThreadNew(BCM_Task_HornController, NULL, &attr);
    if (horn_task_id != NULL) {
        Scheduler_RegisterTask((TaskHandle_t)horn_task_id, HORN_TASK_PERIOD_MS, HORN_TASK_WCET_US);
        return osOK;
    }
    return osError;
}

osStatus_t horn_controller_stop(void)
{
    if (horn_task_id == NULL) {
        return osErrorResource;
    }

    if (osThreadTerminate(horn_task_id) != osOK) {
        return osError;
    }

    horn_task_id = NULL;
    return osOK;
}

void BCM_Task_HornController(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        WCET_START(TASK_HORN);
        uint8_t horn_val = vehicle_horn_button_is_pressed();
        vehicle_buzzer_set(horn_val);
        signal_value_t sv;
        sv.u8 = horn_val;
        DataBus_Write(SIGNAL_BCM_BUZZER, &sv);
        WCET_STOP(TASK_HORN);
        osDelay(HORN_TASK_PERIOD_MS);
    }
}