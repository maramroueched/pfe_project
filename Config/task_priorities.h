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

/* ─── VSS task config (ECU_VSS — Vehicle Speed Service) ──────────────────── */
/* Calculateur de vitesse : potentiomètre (PA5) → pipeline 10 étapes.
 * Période 20 ms (50 Hz), WCET cible 2–5 ms pour justifier un budget CBS
 * séparé et rendre les effets de l'ordonnancement CBS visibles. */
#define VSS_TASK_NAME               "ECU_VSS"
#define VSS_TASK_STACK_SIZE         2048u     /* Historique 100 éch. + stats     */
#define VSS_TASK_PRIORITY           OS_PRIO_FROM_REL(PRIORITY_HIGH)
#define VSS_TASK_PERIOD_MS          20u       /* 50 Hz                           */
#define VSS_TASK_WCET_US            4000u     /* Cible mesurée : 2–5 ms          */

/* Paramètres physiques & seuils de détection */
#define VSS_ADC_MAX                 4095u     /* Résolution 12 bits ADC          */
#define VSS_SPEED_MAX_KMH           130.0f    /* Vitesse pleine échelle (km/h)   */
#define VSS_ADC_OPEN_THRESHOLD      10u       /* < 10 LSB → fil débranché        */
#define VSS_MIN_DISPLAY_KMH   2.0f   /* Vitesse sous laquelle on affiche 0 */
/* NOTE: Pour un potentiomètre rotatif, toutes les valeurs 0-4095 sont
 * valides. Le seuil court-circuit est désactivé (4096 = impossible sur 12b).
 * Un capteur de vitesse réel (Hall) aurait VSS_ADC_SHORT_THRESHOLD ~ 4085. */
#define VSS_ADC_SHORT_THRESHOLD     4096u     /* Désactivé pour pot rotatif       */
#define VSS_JUMP_THRESHOLD_KMH      131.0f    /* Désactivé pour pot rotatif (max=130) */
#define VSS_OVERSPEED_KMH           80.0f     /* Seuil high-speed flag (km/h)    */
#define VSS_HARSH_BRAKE_MS2         (-8.0f)   /* Freinage brusque (m/s²)         */
#define VSS_HARSH_ACCEL_MS2         (3.0f)    /* Accélération forte (m/s²)       */
#define VSS_VEHICLE_MASS_KG         1000.0f   /* Masse simulée pour E=½mv² (kg)  */
#define VSS_IIR_ALPHA               0.35f     /* IIR plus réactif pour pot       */
#define VSS_MA_SIZE   8u
#define VSS_HISTORY_SIZE            100u      /* Historique pour statistiques    */
#define VSS_STATS_EVERY_N_CYCLES    50u       /* Calcul stats toutes les 1 s     */
#define VSS_ADC_INVALID             0xFFFFu   /* Sentinelle lecture échouée      */

/* ─── ECS task config (ECU_ECS — Environmental & Comfort System) ───────── */
/* BME280 : température, humidité, pression cabine pour HVAC/climatisation.
 * Période 100 ms (10 Hz) — cadence typique des capteurs environnementaux. */
#define ECS_SENSOR_TASK_NAME        "ECU_ECS"
#define ECS_SENSOR_TASK_STACK_SIZE  1536u
#define ECS_SENSOR_TASK_PRIORITY    OS_PRIO_FROM_REL(PRIORITY_NORMAL)
#define ECS_SENSOR_TASK_PERIOD_MS   100u
#define ECS_SENSOR_TASK_WCET_US     5000u

/* Seuils confort cabine (automobile) */
#define ECS_COMFORT_TEMP_MIN_C      18.0f     /* Sous ce seuil → chauffage        */
#define ECS_COMFORT_TEMP_MAX_C      26.0f     /* Au-dessus → climatisation        */
#define ECS_HIGH_HUMIDITY_PCT       70.0f     /* Risque buée pare-brise           */
#define ECS_I2C_FAIL_THRESHOLD      3u        /* Lectures I2C consécutives KO    */

/* Modèle dégradé (capteur absent ou ECS_BME280_PRESENT=0) */
#define ECS_DEGRADED_TEMP_C         22.0f
#define ECS_DEGRADED_HUMIDITY_PCT   45.0f
#define ECS_DEGRADED_PRESSURE_PA    101325.0f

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
