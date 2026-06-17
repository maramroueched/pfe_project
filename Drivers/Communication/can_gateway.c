/*
 * can_gateway.c — CAN signal gateway implementation (COM layer)
 *
 * Decodes raw CAN frames into typed PDUs and caches the latest value of each.
 * Pure data transformation: no hardware access, no DataBus access.
 *
 * Frame layouts (big-endian on the wire, classic CAN, DLC in bytes):
 *
 *   CAN_ID_VEHICLE_SPEED (0x100), DLC 2:
 *     data[0..1] = speed_kmh (u16, MSB first)
 *
 *   CAN_ID_ENGINE_DATA (0x110), DLC 3:
 *     data[0..1] = rpm (u16, MSB first)
 *     data[2]    = coolant_temp_c (s8)
 *
 *   CAN_ID_BRAKE_STATUS (0x120), DLC 1:
 *     data[0] bit0 = brake_pressed
 */

#include "can_gateway.h"
#include <string.h>

/* ============================================================
 * Cached PDUs + statistics
 * ============================================================ */

static can_vehicle_speed_t s_speed;
static can_engine_data_t   s_engine;
static can_brake_status_t  s_brake;
static can_gateway_stats_t s_stats;

/* ============================================================
 * Decode helpers
 * ============================================================ */

static uint16_t be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static void decode_vehicle_speed(const bsp_can_frame_t *f)
{
    if (f->dlc >= 2u) {
        s_speed.speed_kmh = be16(&f->data[0]);
    }
}

static void decode_engine_data(const bsp_can_frame_t *f)
{
    if (f->dlc >= 3u) {
        s_engine.rpm            = be16(&f->data[0]);
        s_engine.coolant_temp_c = (int8_t)f->data[2];
    }
}

static void decode_brake_status(const bsp_can_frame_t *f)
{
    if (f->dlc >= 1u) {
        s_brake.brake_pressed = (uint8_t)(f->data[0] & 0x01u);
    }
}

/* ============================================================
 * API
 * ============================================================ */

void CAN_Gateway_Init(void)
{
    memset(&s_speed,  0, sizeof(s_speed));
    memset(&s_engine, 0, sizeof(s_engine));
    memset(&s_brake,  0, sizeof(s_brake));
    memset(&s_stats,  0, sizeof(s_stats));
}

void CAN_Gateway_ProcessFrame(const bsp_can_frame_t *frame)
{
    if (frame == NULL) {
        return;
    }

    s_stats.frames_total++;
    s_stats.last_seen_id = frame->id;

    switch (frame->id) {
    case CAN_ID_VEHICLE_SPEED:
        decode_vehicle_speed(frame);
        s_stats.frames_decoded++;
        break;

    case CAN_ID_ENGINE_DATA:
        decode_engine_data(frame);
        s_stats.frames_decoded++;
        break;

    case CAN_ID_BRAKE_STATUS:
        decode_brake_status(frame);
        s_stats.frames_decoded++;
        break;

    default:
        /* No entry in the vehicle-bus database for this identifier. */
        s_stats.frames_unknown++;
        break;
    }
}

can_vehicle_speed_t CAN_Gateway_GetVehicleSpeed(void)
{
    return s_speed;
}

can_engine_data_t CAN_Gateway_GetEngineData(void)
{
    return s_engine;
}

can_brake_status_t CAN_Gateway_GetBrakeStatus(void)
{
    return s_brake;
}

can_gateway_stats_t CAN_Gateway_GetStats(void)
{
    return s_stats;
}
