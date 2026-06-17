/**
 ******************************************************************************
 * @file    : ecu_seat.c
 * @brief   : Seat Control Module (SEAT) ECU — Service root
 * @note    : Conforme R1 — appels HAL remplacés par des appels BSP.
 ******************************************************************************
 */

#include <stdio.h>
#include <string.h>
#include "ecu_seat.h"
#include "seat_joystick.h"
#include "seat_profiles.h"
#include "seat_vcan_rx.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include "app_log.h"   /* R6: LOG_DEBUG macro */

/* ============================================================
 * SHARED STATE — defined here, extern in ecu_seat.h
 * ============================================================ */
SeatShared_t g_seat = {
    .mode             = SEAT_MODE_MANUAL,
    .current_angle    = 90u,
    .target_angle     = 90u,
    .active_profile   = 0u,
    .seat_occupied    = false,
    .flash_pending    = false,
    .flash_idx        = 0u,
    .flash_dos        = 90u,
    .fsr_from_acm     = 0u,
    .acm_seat_occupied = 0u,
    .joy_center_cal   = SEAT_JOY_CENTER
};

/* ============================================================
 * DMA buffer for ADC1 — [0]=JoyY(PA0)  [1]=JoyX(PA1)
 * ADC1 DMA is HALFWORD-aligned (Core/Src/adc.c), so each scan conversion writes
 * one 16-bit sample. The buffer MUST be 16-bit wide: a uint32_t buffer packed
 * both samples into [0] ((JoyX<<16)|JoyY) and left [1]=0, corrupting every read.
 * ============================================================ */
volatile uint16_t g_seat_adc_buf[2] __attribute__((aligned(4)));

/* ============================================================
 * Private status
 * ============================================================ */
static seat_status_t seat_status = {
    .state          = SEAT_STATE_IDLE,
    .current_angle  = 90u,
    .active_profile = 0u,
    .seat_occupied  = 0u,
    .task_counter   = 0u,
    .error_counter  = 0u
};

/* ============================================================
 * Servo helper
 * ============================================================ */
void Servo_SetAngle(uint16_t angle)
{
    BSP_SEAT_SetServoAngle(angle);
}

/* ============================================================
 * Debug status print — called from seat_profiles_task (100 ms)
 * ============================================================ */
void seat_debug_print(void)
{
#if MEASURE_QUIET
    return;   /* SEAT STATUS box silenced during WCET captures (MEASURE_QUIET) */
#endif
    static const char *mode_names[] = { "MANUEL", "RECALL", "HOLD" };
    const char *mode = (g_seat.mode <= SEAT_MODE_PROFILE_HOLD)
                       ? mode_names[g_seat.mode] : "???";

    char box[256];
    int  p = 0;

#define A(s)  do { int n=(int)strlen(s); memcpy(box+p,s,(size_t)n); p+=n; } while(0)
#define AF(...) do { p += snprintf(box+p,(int)sizeof(box)-p, __VA_ARGS__); } while(0)

    A("+----- SEAT STATUS -----+\r\n");

    if (g_seat.flash_pending) {
        AF("|  Mode : SAVING -> P%u       |\r\n", g_seat.flash_idx + 1u);
    } else if (g_seat.mode == SEAT_MODE_PROFILE_MOVE) {
        AF("|  Mode : RECALL P%u %3u->%3u  |\r\n",
           g_seat.active_profile, g_seat.current_angle, g_seat.target_angle);
    } else {
        AF("|  Mode : %-18s|\r\n", mode);
    }

    AF("|  Dos  : %3u deg            |\r\n", g_seat.current_angle);

    if (g_seat.acm_seat_occupied) {
        AF("|  Siege: OCCUPE (FSR=%u)    |\r\n", g_seat.fsr_from_acm);
    } else {
        A("|  Siege: VIDE              |\r\n");
    }

    AF("|  Mem  : [%c] [%c] [%c]         |\r\n",
       g_seat.profiles[0].valid ? '1' : '.',
       g_seat.profiles[1].valid ? '2' : '.',
       g_seat.profiles[2].valid ? '3' : '.');

    A("+-----------------------+\r\n");
    box[p] = '\0';
    LOG_DEBUG("%s", box);

#undef A
#undef AF
}

static osStatus_t seat_hardware_init(void)
{
    /* Initialize GPIO through BSP */
    BSP_SEAT_GPIO_Init();

    /* Start TIM3 PWM through BSP */
    BSP_SEAT_ServoStart();
    
    /* Set starting angle to 90 degrees */
    Servo_SetAngle(90u);

    /* ADC DMA — JoyY (PA0) + JoyX (PA1) started through BSP */
    BSP_SEAT_ADC_Start(g_seat_adc_buf, 2u);

    return osOK;
}

/* ============================================================
 * PUBLIC API
 * ============================================================ */

osStatus_t ecu_seat_init(void)
{
    LOG_DEBUG("[SEAT] ========== INIT START ==========\r\n");

    if (seat_hardware_init() != osOK) {
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }

    if (seat_joystick_init() != osOK) {
        LOG_DEBUG("[SEAT] init error: seat_joystick_init failed\r\n");
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }
    LOG_DEBUG("[SEAT] seat_joystick_init ok\r\n");

    if (seat_profiles_init() != osOK) {
        LOG_DEBUG("[SEAT] init error: seat_profiles_init failed\r\n");
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }
    LOG_DEBUG("[SEAT] seat_profiles_init ok\r\n");

    if (seat_vcan_rx_init() != osOK) {
        LOG_DEBUG("[SEAT] init error: seat_vcan_rx_init failed\r\n");
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }
    LOG_DEBUG("[SEAT] seat_vcan_rx_init ok\r\n");

    seat_status.state = SEAT_STATE_IDLE;
    LOG_DEBUG("[SEAT] ========== INIT COMPLETE ==========\r\n");
    return osOK;
}

osStatus_t ecu_seat_start_tasks(void)
{
    if (seat_status.state != SEAT_STATE_IDLE) {
        return osErrorResource;
    }

    if (seat_joystick_start() != osOK) {
        LOG_DEBUG("[SEAT] start error: seat_joystick_start failed\r\n");
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }
    LOG_DEBUG("[SEAT] seat_joystick_start ok\r\n");

    if (seat_profiles_start() != osOK) {
        LOG_DEBUG("[SEAT] start error: seat_profiles_start failed\r\n");
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }
    LOG_DEBUG("[SEAT] seat_profiles_start ok\r\n");

    if (seat_vcan_rx_start() != osOK) {
        LOG_DEBUG("[SEAT] start error: seat_vcan_rx_start failed\r\n");
        seat_status.state = SEAT_STATE_ERROR;
        seat_status.error_counter++;
        return osError;
    }
    LOG_DEBUG("[SEAT] seat_vcan_rx_start ok\r\n");

    seat_status.state = SEAT_STATE_RUNNING;
    return osOK;
}

osStatus_t ecu_seat_stop(void)
{
    if (seat_status.state != SEAT_STATE_RUNNING) {
        return osErrorResource;
    }
    if (seat_joystick_stop()  != osOK) { seat_status.error_counter++; return osError; }
    if (seat_profiles_stop()  != osOK) { seat_status.error_counter++; return osError; }
    if (seat_vcan_rx_stop()   != osOK) { seat_status.error_counter++; return osError; }

    BSP_SEAT_ServoStop();
    BSP_SEAT_ADC_Stop();

    seat_status.state = SEAT_STATE_STOPPED;
    return osOK;
}

const seat_status_t *ecu_seat_get_status(void)
{
    seat_status.current_angle  = g_seat.current_angle;
    seat_status.active_profile = g_seat.active_profile;
    seat_status.seat_occupied  = g_seat.acm_seat_occupied;
    return &seat_status;
}

seat_state_t ecu_seat_get_state(void)
{
    return seat_status.state;
}