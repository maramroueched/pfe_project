#ifndef TASK_PRIORITIES_H
#define TASK_PRIORITIES_H


/* Task priorities (OS-agnostic). Define relative levels here and map to
	RTOS-specific priorities only when `USE_CMSIS_RTOS_V2` is defined. */

/* Relative priority levels (higher = more urgent) */
#define PRIORITY_LOW         0
#define PRIORITY_NORMAL      1
#define PRIORITY_HIGH        2
#define PRIORITY_CRITICAL    3

/* Map a relative priority to an OS-specific priority type when requested.
	To enable CMSIS-RTOS mapping, define `USE_CMSIS_RTOS_V2` in your build
	(e.g. via compiler defines or in a RTOS-specific config). This header
	does NOT include CMSIS headers by default to remain OS-agnostic. */
#ifdef USE_CMSIS_RTOS_V2
#include "cmsis_os2.h"
#define OS_PRIO_FROM_REL(r) \
	 ((osPriority_t)(((r) == PRIORITY_CRITICAL) ? osPriorityRealtime : \
						  ((r) == PRIORITY_HIGH) ? osPriorityHigh : \
						  ((r) == PRIORITY_NORMAL) ? osPriorityNormal : osPriorityBelowNormal))
#else
#define OS_PRIO_FROM_REL(r) ((int)(r))
#endif

/* Toggle RTE usage */
#define BCM_USE_RTE 0

/* Detecteur de pluie task config */
#define DETECTEUR_PLUIE_TASK_NAME         "Detecteur_Pluie"
#define DETECTEUR_PLUIE_TASK_STACK_SIZE   256
#define DETECTEUR_PLUIE_TASK_PRIORITY     OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define DETECTEUR_PLUIE_ACTIVE_DELAY_MS   1000
#define DETECTEUR_PLUIE_IDLE_DELAY_MS     100
/* Task period used by scheduler (use active delay as nominal period) */
#define DETECTEUR_PLUIE_TASK_PERIOD_MS    DETECTEUR_PLUIE_ACTIVE_DELAY_MS

/* Door lock task config */
#define VERROUILLAGE_TASK_NAME            "BCM_DoorLock"
#define VERROUILLAGE_TASK_STACK_SIZE      512
#define VERROUILLAGE_TASK_PRIORITY        OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define VERROUILLAGE_TASK_PERIOD_MS       100

/* Headlight task config */
#define HEADLIGHT_TASK_NAME               "BCM_Headlight"
#define HEADLIGHT_TASK_STACK_SIZE         256
#define HEADLIGHT_TASK_PRIORITY           OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define HEADLIGHT_TASK_PERIOD_MS          50
#define HEADLIGHT_DEBOUNCE_MS             200

/* Interior lighting task config */
#define LIGHTING_TASK_NAME                "BCM_Lighting"
#define LIGHTING_TASK_STACK_SIZE          256
#define LIGHTING_TASK_PRIORITY            OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define LIGHTING_TASK_PERIOD_MS           100
#define LIGHTING_DEBOUNCE_MS              200

/* Indicator task config */
#define INDICATOR_TASK_NAME               "BCM_Indicator"
#define INDICATOR_TASK_STACK_SIZE         256
#define INDICATOR_TASK_PRIORITY           OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define INDICATOR_TASK_PERIOD_MS          100
#define INDICATOR_DEBOUNCE_MS             200
#define INDICATOR_BLINK_HALF_PERIOD_MS    500

/* Horn task config */
#define HORN_TASK_NAME                    "BCM_Horn"
#define HORN_TASK_STACK_SIZE              256
#define HORN_TASK_PRIORITY                OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define HORN_TASK_PERIOD_MS               100

/* Default WCET estimates (microseconds) for scheduler admission tests */
#define DEFAULT_TASK_WCET_US              2000

/* Per-task WCETs */
#define DETECTEUR_PLUIE_TASK_WCET_US      3000
#define VERROUILLAGE_TASK_WCET_US         5000
#define HEADLIGHT_TASK_WCET_US            2000
#define LIGHTING_TASK_WCET_US             2000
#define INDICATOR_TASK_WCET_US            1000
#define HORN_TASK_WCET_US                 1000


#endif /* TASK_PRIORITIES_H */