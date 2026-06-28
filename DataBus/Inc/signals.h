/**
  ******************************************************************************
  * @file           : signals.h
  * @brief          : DataBus Signal Catalogue
  * @description    : Typed catalogue of every inter-SWC signal. Each service
  *                   reads/writes these signals through the DataBus API
  *                   (DataBus_Read/DataBus_Write in databus.h).
  *
  *                   Signal ID allocation:
 *                     0x00xx  BCM outputs
 *                     0x01xx  BCM inputs (from physical sensors via BSP)
 *                     0x02xx  ACM outputs
 *                     0x03xx  SEAT outputs
 *                     0x04xx  CAN / vehicle-bus inputs (decoded by CAN gateway)
 *                     0x05xx  VSS outputs
 *                     0x06xx  ECS outputs (Environmental & Comfort System)
  ******************************************************************************
  */

#ifndef DATABUS_SIGNALS_H
#define DATABUS_SIGNALS_H

#include <stdint.h>

/* -------------------------------------------------------------------------
 * Signal identifiers
 * ---------------------------------------------------------------------- */
typedef enum {
    /* BCM outputs */
    SIGNAL_BCM_WIPER_SPEED      = 0x0001,  /* uint8_t  — 0=off 1=slow 2=fast */
    SIGNAL_BCM_HEADLIGHT_STATE  = 0x0002,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_INDICATOR_LEFT   = 0x0003,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_INDICATOR_RIGHT  = 0x0004,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_BUZZER           = 0x0005,  /* uint8_t  — 0=off 1=on           */
    SIGNAL_BCM_DOOR_LOCKED      = 0x0006,  /* uint8_t  — 0=unlocked 1=locked  */
    SIGNAL_BCM_INTERIOR_LIGHT   = 0x0007,  /* uint8_t  — 0=off 1=on           */

    /* BCM inputs (sensor readings published by BCM SWC)                      */
    SIGNAL_BCM_RAIN_DETECTED    = 0x0101,  /* uint8_t  — 0=dry 1=rain         */
    SIGNAL_BCM_DOOR_OPEN        = 0x0102,  /* uint8_t  — 0=closed 1=open      */

    /* ACM outputs                                                             */
    SIGNAL_ACM_THROTTLE_CMD     = 0x0201,  /* uint16_t — throttle % × 100 (legacy) */
    SIGNAL_ACM_BRAKE_CMD        = 0x0202,  /* uint16_t — brake pressure Pa (legacy) */
    SIGNAL_ACM_CRASH_DETECTED   = 0x0203,  /* uint8_t  — 0=ok 1=crash            */
    SIGNAL_ACM_AIRBAG_DEPLOYED  = 0x0204,  /* uint8_t  — 0=no 1=deployed         */
    SIGNAL_ACM_SEATBELT_WARN    = 0x0205,  /* uint8_t  — 0=ok 1=warning          */
    SIGNAL_ACM_FSR_VALUE        = 0x0206,  /* uint16_t — raw ADC FSR (0-4095)    */
    SIGNAL_ACM_SEAT_OCCUPIED    = 0x0207,  /* uint8_t  — 0=vide 1=occupé         */
    SIGNAL_ACM_VEHICLE_SPEED    = 0x0208,  /* uint16_t — kmh × 10                */
    SIGNAL_ACM_SYSTEM_STATUS    = 0x0209,  /* uint8_t  — 0=ok 1=crash 2=safe-mode */

    /* SEAT outputs */
    SIGNAL_SEAT_POSITION_CMD    = 0x0301,  /* int16_t  — seat angle degrees      */
    SIGNAL_SEAT_PROFILE         = 0x0302,  /* uint8_t  — profil actif (1-3, 0=manuel) */
    SIGNAL_SEAT_OCCUPIED        = 0x0303,  /* uint8_t  — 0=vide 1=occupé (depuis ACM) */

    /* CAN / vehicle-bus inputs — decoded by CAN gateway, published by svc_can_reader */
    SIGNAL_CAN_VEHICLE_SPEED    = 0x0401,  /* uint16_t — speed km/h                  */
    SIGNAL_CAN_ENGINE_DATA_RPM  = 0x0402,  /* uint16_t — engine RPM                  */
    SIGNAL_CAN_ENGINE_TEMP      = 0x0403,  /* int8_t   — coolant temperature °C      */
    SIGNAL_CAN_BRAKE_PRESSED    = 0x0404,  /* uint8_t  — 0=released 1=pressed         */

    /* ECU_VSS outputs — Vehicle Speed Service (potentiomètre PA5)               */
    SIGNAL_VSS_SPEED_RAW        = 0x0501,  /* uint16_t — vitesse brute km/h ×10       */
    SIGNAL_VSS_SPEED_FILTERED   = 0x0502,  /* uint16_t — vitesse filtrée IIR km/h ×10 */
    SIGNAL_VSS_ACCELERATION     = 0x0503,  /* int16_t  — accélération m/s² ×100      */
    SIGNAL_VSS_DISTANCE         = 0x0504,  /* uint32_t — distance cumulée m ×10       */
    SIGNAL_VSS_KINETIC_ENERGY   = 0x0505,  /* uint32_t — énergie cinétique J (m=1 t) */
    SIGNAL_VSS_HIGH_SPEED_FLAG  = 0x0506,  /* uint8_t  — 1 si vitesse > seuil         */
    SIGNAL_VSS_HARSH_BRAKING    = 0x0507,  /* uint8_t  — 1 si freinage brusque        */
    SIGNAL_VSS_SENSOR_FAULT     = 0x0508,  /* uint8_t  — 1 si défaut capteur          */
    SIGNAL_VSS_AVG_SPEED        = 0x0509,  /* uint16_t — vitesse moyenne km/h ×10     */
    SIGNAL_VSS_MAX_SPEED        = 0x050A,  /* uint16_t — vitesse max km/h ×10         */

    /* ECU_ECS outputs — Environmental & Comfort System (BME280)                */
    SIGNAL_ECS_TEMP_C           = 0x0601,  /* int16_t  — température °C ×10           */
    SIGNAL_ECS_HUMIDITY         = 0x0602,  /* uint16_t — humidité % ×100              */
    SIGNAL_ECS_PRESSURE_PA      = 0x0603,  /* uint32_t — pression atmosphérique Pa    */
    SIGNAL_ECS_DEW_POINT_C      = 0x0604,  /* int16_t  — point de rosée °C ×10        */
    SIGNAL_ECS_ALTITUDE_M       = 0x0605,  /* int16_t  — altitude barométrique m      */
    SIGNAL_ECS_SENSOR_FAULT     = 0x0606,  /* uint8_t  — 0=ok 1=fault                 */
    SIGNAL_ECS_COMFORT_COLD     = 0x0607,  /* uint8_t  — 1 si T < seuil confort       */
    SIGNAL_ECS_COMFORT_HOT      = 0x0608,  /* uint8_t  — 1 si T > seuil confort       */
    SIGNAL_ECS_HIGH_HUMIDITY    = 0x0609,  /* uint8_t  — 1 si HR > seuil              */

    /* Sentinel — must remain last */
    SIGNAL_COUNT                = 0x060A
} signal_id_t;

/* -------------------------------------------------------------------------
 * Aliases présentation ECU_SDV (slide 11) — mêmes slots que SIGNAL_CAN_*
 * ---------------------------------------------------------------------- */
#define SIG_CAN_VEHICLE_SPEED   SIGNAL_CAN_VEHICLE_SPEED
#define SIG_CAN_ENGINE_RPM      SIGNAL_CAN_ENGINE_DATA_RPM
#define SIG_CAN_ENGINE_TEMP     SIGNAL_CAN_ENGINE_TEMP
#define SIG_CAN_BRAKE_PRESSED   SIGNAL_CAN_BRAKE_PRESSED

/* -------------------------------------------------------------------------
 * Signal value union — at most 4 bytes per slot
 * ---------------------------------------------------------------------- */
typedef union {
    uint8_t  u8;
    int8_t   s8;
    uint16_t u16;
    int16_t  s16;
    uint32_t u32;
    int32_t  s32;
} signal_value_t;

/* -------------------------------------------------------------------------
 * Signal descriptor stored in the bus
 * ---------------------------------------------------------------------- */
typedef struct {
    signal_value_t value;
    uint32_t       last_update_tick; /* osKernelGetTickCount() */
    uint8_t        valid;            /* 0 = never written      */
} signal_slot_t;

#endif /* DATABUS_SIGNALS_H */
