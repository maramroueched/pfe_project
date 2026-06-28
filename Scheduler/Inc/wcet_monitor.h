#ifndef WCET_MONITOR_H
#define WCET_MONITOR_H

#include <stdint.h>
#include "../../Config/app_config.h"

typedef enum {
    TASK_DETECTEUR_PLUIE = 0,
    TASK_VERROUILLAGE,
    TASK_HEADLIGHT,
    TASK_LIGHTING,
    TASK_INDICATOR,
    TASK_HORN,
    /* ACM tasks */
    TASK_ACM_SENSORS,
    TASK_ACM_DECISION,
    TASK_ACM_ACTUATORS,
    TASK_ACM_SAFETY,
    /* SEAT tasks */
    TASK_SEAT_JOYSTICK,
    TASK_SEAT_PROFILES,
    TASK_SEAT_VCAN_RX,
    /* CAN board-level service */
    TASK_CAN_READER,
    /* VSS — Vehicle Speed Service */
    TASK_VSS,
    /* ECS — Environmental & Comfort System */
    TASK_ECS_SENSOR,
#if defined(ENABLE_STRESS) && ENABLE_STRESS
    /* Synthetic CPU-load tasks (2nd experiment: overload) */
    TASK_LOAD_FUSION,
    TASK_LOAD_VISION,
    TASK_LOAD_GPS,
    TASK_LOAD_AQM,
#endif
    TASK_SCHED_MAX
} sched_task_id_t;

typedef struct {
    uint32_t wcet_max;
    uint32_t wcet_min;
    uint32_t wcet_avg;
    uint32_t wcet_total;
    uint32_t execution_count;
    uint32_t deadline_misses;
} task_wcet_metrics_t;

extern task_wcet_metrics_t task_metrics[TASK_SCHED_MAX];
extern uint32_t wcet_start_cycles[TASK_SCHED_MAX];
extern uint32_t task_periods_ms[TASK_SCHED_MAX];

void wcet_monitor_init(void);
void wcet_monitor_start(sched_task_id_t id);
void wcet_monitor_stop(sched_task_id_t id);
void wcet_monitor_register_task_period(sched_task_id_t id, uint32_t period_ms);
void wcet_monitor_start_reporting(void);
void Metrics_DumpCSV(void);

#if defined(ENABLE_SCHEDULER_MONITOR) && ENABLE_SCHEDULER_MONITOR
#define WCET_START(id) wcet_monitor_start(id)
#define WCET_STOP(id)  wcet_monitor_stop(id)
#else
#define WCET_START(id) do { } while(0)
#define WCET_STOP(id)  do { } while(0)
#endif

#endif /* WCET_MONITOR_H */
