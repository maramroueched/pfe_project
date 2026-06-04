#include "main.h"
#include "verrouillage.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "vehicle_actuators.h"
#include "vehicle_sensors.h"
#include "../../../../DataBus/Inc/databus.h"
static osThreadId_t verrouillage_task_id = NULL;

osStatus_t verrouillage_init(void)
{
    return osOK;
}

osStatus_t verrouillage_start(void)
{
    if (verrouillage_task_id != NULL) {
        return osErrorResource;
    }

    const osThreadAttr_t attr = {
        .name = VERROUILLAGE_TASK_NAME,
        .stack_size = VERROUILLAGE_TASK_STACK_SIZE * 4,
        .priority = VERROUILLAGE_TASK_PRIORITY
    };

    verrouillage_task_id = osThreadNew(BCM_Task_DoorLockController, NULL, &attr);
    if (verrouillage_task_id != NULL) {
        Scheduler_RegisterTask((TaskHandle_t)verrouillage_task_id, VERROUILLAGE_TASK_PERIOD_MS, VERROUILLAGE_TASK_WCET_US);
        return osOK;
    }
    return osError;
}

osStatus_t verrouillage_stop(void)
{
    if (verrouillage_task_id == NULL) {
        return osErrorResource;
    }

    if (osThreadTerminate(verrouillage_task_id) != osOK) {
        return osError;
    }

    verrouillage_task_id = NULL;
    return osOK;
}

void BCM_Task_DoorLockController(void *pvParameters)
{
    (void)pvParameters;

    static uint8_t last_door_state = 0xFF;
    static int16_t pulse_duration = 0;

    for (;;) {
        WCET_START(TASK_VERROUILLAGE);
        uint8_t door_state = vehicle_door_sensor_is_active();
        signal_value_t sv;
        sv.u8 = door_state;
        DataBus_Write(SIGNAL_BCM_DOOR_OPEN, &sv);

        if (door_state != last_door_state) {
            vehicle_door_relay_set(1u);
            pulse_duration = 500;
        }

        last_door_state = door_state;

        if (pulse_duration > 0) {
            pulse_duration -= 100;
            if (pulse_duration <= 0) {
                vehicle_door_relay_set(0u);
            }
        }

        WCET_STOP(TASK_VERROUILLAGE);
        osDelay(VERROUILLAGE_TASK_PERIOD_MS);
    }
}