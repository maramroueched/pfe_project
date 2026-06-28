/**
 ******************************************************************************
 * @file    : ecs_sensor.h
 * @brief   : ECU_ECS sensor task — Interface interne
 ******************************************************************************
 */

#ifndef ECS_SENSOR_H
#define ECS_SENSOR_H

#include "cmsis_os2.h"
#include "ecu_ecs.h"

osStatus_t        ecs_sensor_task_init(void);
osStatus_t        ecs_sensor_task_start(void);
osStatus_t        ecs_sensor_task_stop(void);
void              ecs_sensor_task_fn(void *argument);
const ECS_Data_t *ecs_sensor_task_get_data(void);

#endif /* ECS_SENSOR_H */
