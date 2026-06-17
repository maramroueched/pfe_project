/* No "main.h": BCM SWC uses BSP/driver wrappers, not the STM32 HAL. */
#include "cmsis_os2.h"
#include "verrouillage.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "fault_codes.h"
#include "fim.h"
#include "vehicle_actuators.h"
#include "vehicle_sensors.h"
#include "databus.h"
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

    /* Seed from the actual sensor so the first cycle does NOT see a phantom
     * "change" and energise the relay at boot. */
    uint8_t  last_door_state = vehicle_door_sensor_is_active();
    int16_t  pulse_duration  = 0;
    uint8_t  locked          = (last_door_state == 0u) ? 1u : 0u;

    for (;;) {
        WCET_START(TASK_VERROUILLAGE);
        uint8_t door_state = vehicle_door_sensor_is_active();

        signal_value_t sv;
        sv.u8 = door_state;
        DataBus_Write(SIGNAL_BCM_DOOR_OPEN, &sv);

        /* Door closed (sensor inactive) → locked; open → unlocked. Actuate the
         * relay only on an actual transition, and only if BCM is not inhibited. */
        if (door_state != last_door_state) {
            locked = (door_state == 0u) ? 1u : 0u;
            if (FiM_IsServiceAllowed(FAULT_DOMAIN_BCM)) {
                vehicle_door_relay_set(1u);
                pulse_duration = VERROUILLAGE_PULSE_MS;
            }
        }
        last_door_state = door_state;

        /* Publish the lock state (was never published before). */
        sv.u8 = locked;
        DataBus_Write(SIGNAL_BCM_DOOR_LOCKED, &sv);

        if (pulse_duration > 0) {
            pulse_duration -= VERROUILLAGE_TASK_PERIOD_MS;
            if (pulse_duration <= 0) {
                vehicle_door_relay_set(0u);
            }
        }

        WCET_STOP(TASK_VERROUILLAGE);
        osDelay(VERROUILLAGE_TASK_PERIOD_MS);
    }
}