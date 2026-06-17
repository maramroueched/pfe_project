#ifndef TASK_PRIORITIES_H
#define TASK_PRIORITIES_H

/* Pull in the selected vehicle profile FIRST so per-vehicle overrides win over
 * the #ifndef-guarded defaults below (ECU Configuration layer). */
#include "app_config.h"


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

/* Detecteur de pluie task config */
#define DETECTEUR_PLUIE_TASK_NAME         "Detecteur_Pluie"
#define DETECTEUR_PLUIE_TASK_STACK_SIZE   256
#define DETECTEUR_PLUIE_TASK_PRIORITY     OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#ifndef DETECTEUR_PLUIE_ACTIVE_DELAY_MS
#define DETECTEUR_PLUIE_ACTIVE_DELAY_MS   1000   /* overridable per vehicle profile */
#endif
#define DETECTEUR_PLUIE_IDLE_DELAY_MS     100
/* Task period used by scheduler (use active delay as nominal period) */
#define DETECTEUR_PLUIE_TASK_PERIOD_MS    DETECTEUR_PLUIE_ACTIVE_DELAY_MS

/* Door lock task config */
#define VERROUILLAGE_TASK_NAME            "BCM_DoorLock"
#define VERROUILLAGE_TASK_STACK_SIZE      512
#define VERROUILLAGE_TASK_PRIORITY        OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define VERROUILLAGE_TASK_PERIOD_MS       100
#define VERROUILLAGE_PULSE_MS             500   /* lock-relay energise pulse width */

/* Headlight task config */
#define HEADLIGHT_TASK_NAME               "BCM_Headlight"
#define HEADLIGHT_TASK_STACK_SIZE         256
#define HEADLIGHT_TASK_PRIORITY           OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define HEADLIGHT_TASK_PERIOD_MS          50
#define HEADLIGHT_DEBOUNCE_MS             200
#define HEADLIGHT_STUCK_FAULT_COUNT       200u  /* cycles of held button → stuck fault */

/* Rain detector: consecutive frozen-reading cycles before "sensor stuck" fault */
#define BCM_RAIN_STUCK_FAULT_COUNT        200u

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
#ifndef INDICATOR_BLINK_HALF_PERIOD_MS
#define INDICATOR_BLINK_HALF_PERIOD_MS    500   /* overridable per vehicle profile */
#endif

/* Horn task config */
#define HORN_TASK_NAME                    "BCM_Horn"
#define HORN_TASK_STACK_SIZE              256
#define HORN_TASK_PRIORITY                OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define HORN_TASK_PERIOD_MS               100

/* BCM root task config (R3 — behavioral params in task_priorities.h) */
#define TASK_BCM_STACK                    256
#define TASK_BCM_PRIORITY                 OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define TASK_BCM_PERIOD_MS                100

/* BCM rain detector / servo behavioral params */
#define BCM_RAIN_DEBOUNCE_COUNT           3
#define BCM_RAIN_DEBOUNCE_PERIOD_MS       50
#define BCM_SERVO_MOVEMENT_STEP           5
#define BCM_SERVO_MOVEMENT_DELAY_MS       50

/* Default WCET estimates (microseconds) for scheduler admission tests */
#define DEFAULT_TASK_WCET_US              2000

/* Per-task WCETs */
#define DETECTEUR_PLUIE_TASK_WCET_US      3000
#define VERROUILLAGE_TASK_WCET_US         2000
#define HEADLIGHT_TASK_WCET_US            2000
#define LIGHTING_TASK_WCET_US             2000
#define INDICATOR_TASK_WCET_US            1000
#define HORN_TASK_WCET_US                 1000


/* ─── ACM task configs ──────────────────────────────────────────────────── */
#define ACM_SENSORS_TASK_NAME           "ACM_Sensors"
#define ACM_SENSORS_TASK_STACK_SIZE     512
#define ACM_SENSORS_TASK_PRIORITY       OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define ACM_SENSORS_TASK_PERIOD_MS      20
#define ACM_SENSORS_TASK_WCET_US        1500

#define ACM_DECISION_TASK_NAME          "ACM_Decision"
#define ACM_DECISION_TASK_STACK_SIZE    512
#define ACM_DECISION_TASK_PRIORITY      OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define ACM_DECISION_TASK_PERIOD_MS     20
#define ACM_DECISION_TASK_WCET_US       2000

#define ACM_ACTUATORS_TASK_NAME         "ACM_Actuators"
#define ACM_ACTUATORS_TASK_STACK_SIZE   256
#define ACM_ACTUATORS_TASK_PRIORITY     OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define ACM_ACTUATORS_TASK_PERIOD_MS    10
#define ACM_ACTUATORS_TASK_WCET_US      1000

#define ACM_SAFETY_TASK_NAME            "ACM_Safety"
#define ACM_SAFETY_TASK_STACK_SIZE      512
#define ACM_SAFETY_TASK_PRIORITY        OS_PRIO_FROM_REL(PRIORITY_CRITICAL)
#define ACM_SAFETY_TASK_PERIOD_MS       50
#define ACM_SAFETY_TASK_WCET_US         1500

/* ACM loop periods (osDelay at the end of each task cycle).
 * Kept equal to the registered task period so the scheduler model and the
 * actual loop cadence stay in sync (single source of truth). */
#define ACM_CYCLE_SENSORS_MS            ACM_SENSORS_TASK_PERIOD_MS
#define ACM_CYCLE_DECISION_MS           ACM_DECISION_TASK_PERIOD_MS
#define ACM_CYCLE_ACTUATORS_MS          ACM_ACTUATORS_TASK_PERIOD_MS
#define ACM_CYCLE_SAFETY_MS             ACM_SAFETY_TASK_PERIOD_MS

/* ACM behavioral timing/thresholds are centralised in Config/acm_config.h
 * (reached by ACM sources via ecu_acm.h). */

/* ─── SEAT joystick task config ─────────────────────────────────────────── */
#define SEAT_JOYSTICK_TASK_NAME         "SEAT_Joystick"
#define SEAT_JOYSTICK_TASK_STACK_SIZE   512
#define SEAT_JOYSTICK_TASK_PRIORITY     OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define SEAT_JOYSTICK_TASK_PERIOD_MS    50
#define SEAT_JOYSTICK_TASK_WCET_US      1500

#define SEAT_PROFILES_TASK_NAME         "SEAT_Profiles"
#define SEAT_PROFILES_TASK_STACK_SIZE   512
#define SEAT_PROFILES_TASK_PRIORITY     OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define SEAT_PROFILES_TASK_PERIOD_MS    100
#define SEAT_PROFILES_TASK_WCET_US      2000

#define SEAT_OLED_TASK_NAME             "SEAT_OLED"
#define SEAT_OLED_TASK_STACK_SIZE       512
#define SEAT_OLED_TASK_PRIORITY         OS_PRIO_FROM_REL(PRIORITY_LOW)
#define SEAT_OLED_TASK_PERIOD_MS        200
#define SEAT_OLED_TASK_WCET_US          4000

#define SEAT_VCAN_RX_TASK_NAME          "SEAT_VCAN_RX"
#define SEAT_VCAN_RX_TASK_STACK_SIZE    256
#define SEAT_VCAN_RX_TASK_PRIORITY      OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define SEAT_VCAN_RX_TASK_PERIOD_MS     50
#define SEAT_VCAN_RX_TASK_WCET_US       1000

/* ─── CAN service task config (svc_can_reader) ──────────────────────────── */
/* Board-level service: consumes the BSP_CAN frame queue, decodes through the
 * CAN gateway and republishes the result into the DataBus. Runs at HIGH so
 * incoming vehicle-bus data (speed, rpm, brakes) is not starved by the slower
 * actuator tasks. */
#define TASK_CAN_READER_NAME            "SVC_CAN_Reader"
#define TASK_CAN_READER_STACK           256
#define TASK_CAN_READER_PRIORITY        OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define TASK_CAN_READER_PERIOD_MS       50
#define TASK_CAN_READER_WCET_US         1200

/* SEAT timing constants (R3 — no magic numbers in service code) */
#define SEAT_JOYSTICK_DEBOUNCE_MS       50u   /* Button debounce filter (ms) */
#define SEAT_JOYSTICK_CAL_DELAY_MS      5u    /* ADC sampling delay during calibration (ms) */
#define SEAT_PROFILES_LED_BLINK_MS      80u   /* LED blink half-period for profile save confirm (ms) */

/* SEAT behavioral params (R3 — moved from ecu_seat.h) */
#define SEAT_SERVO_RAMP_STEP            2u    /* deg/tick during profile recall */
#define SEAT_JOY_DEADZONE               150u  /* deadband around joystick center */
#ifndef SEAT_JOY_SPEED_MAX
#define SEAT_JOY_SPEED_MAX              30u   /* max angular speed (overridable per profile) */
#endif
#define SEAT_JOY_ADC_MAX                4095u /* 12-bit ADC full scale (for span calc) */

#endif /* TASK_PRIORITIES_H */
