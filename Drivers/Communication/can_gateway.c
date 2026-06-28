#include "can_gateway.h"
#include <string.h>
#include <stdint.h>

static can_vehicle_speed_t s_vehicle_speed = { .data_valid = false };
static can_engine_data_t   s_engine_data   = { .data_valid = false };
static can_brake_status_t  s_brake_status  = { .data_valid = false };
static can_gateway_stats_t s_stats         = { 0 };

static void decode_vehicle_speed(const bsp_can_frame_t *frame)
{
    if (frame->dlc < 2u) {
        s_stats.decode_errors++;
        return;
    }

    uint16_t raw_speed = ((uint16_t)frame->data[0] << 8u) | (uint16_t)frame->data[1];
    s_vehicle_speed.speed_kmh  = raw_speed / 100u;
    s_vehicle_speed.data_valid = true;
}

static void decode_engine_data(const bsp_can_frame_t *frame)
{
    if (frame->dlc < 3u) {
        s_stats.decode_errors++;
        return;
    }

    uint16_t raw_rpm = ((uint16_t)frame->data[0] << 8u) | (uint16_t)frame->data[1];
    s_engine_data.rpm            = raw_rpm / 4u;
    s_engine_data.coolant_temp_c = (int8_t)((int16_t)frame->data[2] - 40);
    s_engine_data.engine_running = (s_engine_data.rpm > 0u);
    s_engine_data.data_valid     = true;
}

static void decode_brake_status(const bsp_can_frame_t *frame)
{
    if (frame->dlc < 2u) {
        s_stats.decode_errors++;
        return;
    }

    s_brake_status.brake_pressed  = (frame->data[0] & 0x01u) != 0u;
    s_brake_status.brake_pressure = (uint8_t)(frame->data[1] / 2u);
    s_brake_status.data_valid     = true;
}

void CAN_Gateway_Init(void)
{
    memset(&s_vehicle_speed, 0, sizeof(s_vehicle_speed));
    memset(&s_engine_data,   0, sizeof(s_engine_data));
    memset(&s_brake_status,  0, sizeof(s_brake_status));
    memset(&s_stats,         0, sizeof(s_stats));
}

void CAN_Gateway_ProcessFrame(const bsp_can_frame_t *frame)
{
    if (frame == NULL) {
        return;
    }

    s_stats.frames_processed++;
    s_stats.last_seen_id = frame->id;

    if (frame->is_remote) {
        return;
    }

    switch (frame->id) {
    case CAN_ID_VEHICLE_SPEED:
        decode_vehicle_speed(frame);
        break;

    case CAN_ID_ENGINE_DATA:
        decode_engine_data(frame);
        break;

    case CAN_ID_BRAKE_STATUS:
        decode_brake_status(frame);
        break;

    default:
        s_stats.frames_unknown++;
        break;
    }
}

can_gateway_stats_t CAN_Gateway_GetStats(void)
{
    return s_stats;
}

can_vehicle_speed_t CAN_Gateway_GetVehicleSpeed(void)
{
    return s_vehicle_speed;
}

can_engine_data_t CAN_Gateway_GetEngineData(void)
{
    return s_engine_data;
}

can_brake_status_t CAN_Gateway_GetBrakeStatus(void)
{
    return s_brake_status;
}
