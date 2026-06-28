/**
 ******************************************************************************
 * @file    : ecu_ecs.c
 * @brief   : Environmental & Comfort System — Service principal
 ******************************************************************************
 */

#include "ecu_ecs.h"
#include "ecs_sensor.h"
#include "app_log.h"
#include <string.h>

static ecs_status_t s_ecs_status = {
    .state         = ECS_STATE_IDLE,
    .sensor_fault  = 0u,
    .task_counter  = 0u,
    .error_counter = 0u
};

osStatus_t ecu_ecs_init(void)
{
    LOG_ECS("[ECS] ========== INIT START ==========\r\n");

    if (ecs_sensor_task_init() != osOK) {
        LOG_ECS("[ECS] ecs_sensor_task_init failed\r\n");
        s_ecs_status.state = ECS_STATE_ERROR;
        s_ecs_status.error_counter++;
        return osError;
    }

    s_ecs_status.state = ECS_STATE_IDLE;
    LOG_ECS("[ECS] ========== INIT COMPLETE ==========\r\n");
    return osOK;
}

osStatus_t ecu_ecs_start_tasks(void)
{
    if (s_ecs_status.state != ECS_STATE_IDLE) {
        return osErrorResource;
    }

    if (ecs_sensor_task_start() != osOK) {
        LOG_ECS("[ECS] ecs_sensor_task_start failed\r\n");
        s_ecs_status.state = ECS_STATE_ERROR;
        s_ecs_status.error_counter++;
        return osError;
    }

    s_ecs_status.state = ECS_STATE_RUNNING;
    return osOK;
}

osStatus_t ecu_ecs_stop(void)
{
    if (s_ecs_status.state != ECS_STATE_RUNNING) {
        return osErrorResource;
    }

    if (ecs_sensor_task_stop() != osOK) {
        s_ecs_status.error_counter++;
        return osError;
    }

    s_ecs_status.state = ECS_STATE_STOPPED;
    return osOK;
}

const ecs_status_t *ecu_ecs_get_status(void)
{
    const ECS_Data_t *d = ecu_ecs_get_data();
    if (d != NULL) {
        s_ecs_status.sensor_fault  = d->sensor_fault_flag;
        s_ecs_status.task_counter  = d->cycle_count;
        s_ecs_status.error_counter = d->fault_count;
    }
    return &s_ecs_status;
}

ecs_state_t ecu_ecs_get_state(void)
{
    return s_ecs_status.state;
}

const ECS_Data_t *ecu_ecs_get_data(void)
{
    return ecs_sensor_task_get_data();
}
