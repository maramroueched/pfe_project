#ifndef CAN_GATEWAY_H
#define CAN_GATEWAY_H

/*
 * can_gateway.h — CAN signal gateway (COM layer)
 *
 * Layering (see bsp_can.h):
 *   bsp_can (raw frames)  →  can_gateway (THIS, decode)  →  svc_can_reader (DataBus)
 *
 * Responsibility:
 *   - Map raw CAN frames (bsp_can_frame_t) onto typed application PDUs.
 *   - Cache the latest decoded value of each known message.
 *   - Keep reception statistics (totals, unknown IDs).
 *
 * What this layer does NOT do:
 *   - Touch the hardware / RX queue → that is bsp_can.
 *   - Write to the DataBus → that is svc_can_reader (a driver must not depend
 *     on a middleware; doing so would invert the layer hierarchy).
 */

#include <stdint.h>
#include "bsp_can.h"

/* ============================================================
 * CAN message identifiers (vehicle-bus database)
 * ============================================================ */
#define CAN_ID_VEHICLE_SPEED   0x100u   /* 1 message: speed                       */
#define CAN_ID_ENGINE_DATA     0x110u   /* 1 message: rpm + coolant temperature   */
#define CAN_ID_BRAKE_STATUS    0x120u   /* 1 message: brake pedal status          */

/* ============================================================
 * Decoded application PDUs
 * ============================================================ */

typedef struct {
    uint16_t speed_kmh;     /* Vehicle speed, km/h */
} can_vehicle_speed_t;

typedef struct {
    uint16_t rpm;           /* Engine speed, rev/min       */
    int8_t   coolant_temp_c;/* Coolant temperature, °C     */
} can_engine_data_t;

typedef struct {
    uint8_t brake_pressed;  /* 0 = released, 1 = pressed */
} can_brake_status_t;

/* ============================================================
 * Gateway statistics
 * ============================================================ */

typedef struct {
    uint32_t frames_total;   /* Frames passed to CAN_Gateway_ProcessFrame() */
    uint32_t frames_decoded; /* Frames matched to a known ID                */
    uint32_t frames_unknown; /* Frames with no matching ID                  */
    uint32_t last_seen_id;   /* Identifier of the most recent frame         */
} can_gateway_stats_t;

/* ============================================================
 * API
 * ============================================================ */

/** Reset all cached PDUs and statistics. Call once before processing. */
void CAN_Gateway_Init(void);

/**
 * @brief Decode one raw frame and update the matching cached PDU.
 * @param frame Raw frame from bsp_can. Ignored if NULL.
 */
void CAN_Gateway_ProcessFrame(const bsp_can_frame_t *frame);

/* Getters — return the latest decoded value (zero-initialised until seen). */
can_vehicle_speed_t CAN_Gateway_GetVehicleSpeed(void);
can_engine_data_t   CAN_Gateway_GetEngineData(void);
can_brake_status_t  CAN_Gateway_GetBrakeStatus(void);

/** Snapshot of the gateway statistics. */
can_gateway_stats_t CAN_Gateway_GetStats(void);

#endif /* CAN_GATEWAY_H */
