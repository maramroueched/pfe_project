#ifndef CAN_GATEWAY_H
#define CAN_GATEWAY_H

/*
 * can_gateway.h — Décodage des trames CAN véhicule
 *
 * BSP_CAN (frames brutes) → can_gateway (signaux décodés) → svc_can_reader (DataBus)
 */

#include "bsp_can.h"
#include <stdint.h>
#include <stdbool.h>

#define CAN_ID_OBD_REQUEST          0x7DFu
#define CAN_ID_OBD_RESPONSE_BASE    0x7E8u

#define CAN_ID_VEHICLE_SPEED          0x0B0u
#define CAN_ID_ENGINE_DATA            0x130u
#define CAN_ID_BRAKE_STATUS           0x0D0u
#define CAN_ID_DOORS_WINDOWS          0x220u
#define CAN_ID_LIGHTS_STATUS          0x260u
#define CAN_ID_STEERING_ANGLE         0x0C0u
#define CAN_ID_ACCELERATOR            0x120u

typedef struct {
    uint16_t speed_kmh;
    bool     data_valid;
} can_vehicle_speed_t;

typedef struct {
    uint16_t rpm;
    int8_t   coolant_temp_c;
    bool     engine_running;
    bool     data_valid;
} can_engine_data_t;

typedef struct {
    bool     brake_pressed;
    uint8_t  brake_pressure;
    bool     data_valid;
} can_brake_status_t;

typedef struct {
    uint32_t frames_processed;
    uint32_t frames_unknown;
    uint32_t decode_errors;
    uint32_t last_seen_id;
} can_gateway_stats_t;

void CAN_Gateway_Init(void);
void CAN_Gateway_ProcessFrame(const bsp_can_frame_t *frame);
can_gateway_stats_t CAN_Gateway_GetStats(void);
can_vehicle_speed_t CAN_Gateway_GetVehicleSpeed(void);
can_engine_data_t   CAN_Gateway_GetEngineData(void);
can_brake_status_t  CAN_Gateway_GetBrakeStatus(void);

#endif /* CAN_GATEWAY_H */
