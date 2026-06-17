/**
 ******************************************************************************
 * @file    : seat_joystick.c
 * @brief   : SEAT Joystick Task — Conforme R1 & Mesures WCET
 ******************************************************************************
 */

#include <string.h>
#include <stdlib.h>
#include "seat_joystick.h"
#include "../../../src/ecu_seat_internal.h"  /* R2: shared state (g_seat, g_seat_adc_buf) */
#include "app_log.h"                          /* R6: LOG_DEBUG macro */
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"

/* g_seat_adc_buf is declared in ecu_seat_internal.h */

/* Private handle */
static osThreadId_t task_id = NULL;

/* ── Button FSM types ── */
typedef enum { BTN_STATE_IDLE, BTN_STATE_DEBOUNCE, BTN_STATE_HELD } BtnState_t;
typedef enum { BTN_NONE, BTN_SHORT, BTN_LONG }                      BtnEvent_t;

static struct {
    BtnState_t state;
    uint32_t   tick_press;
    uint32_t   tick_debounce;
} btn_ctx[3];

/* ── Button FSM ── */
static BtnEvent_t Button_Update(uint8_t idx)
{
    bool pressed = false;
    if (idx == 0u) pressed = (BSP_SEAT_Button_P1_IsPressed() != 0u);
    else if (idx == 1u) pressed = (BSP_SEAT_Button_P2_IsPressed() != 0u);
    else if (idx == 2u) pressed = (BSP_SEAT_Button_P3_IsPressed() != 0u);

    uint32_t now = osKernelGetTickCount();

    switch (btn_ctx[idx].state) {
        case BTN_STATE_IDLE:
            if (pressed) {
                btn_ctx[idx].tick_debounce = now;
                btn_ctx[idx].state = BTN_STATE_DEBOUNCE;
                LOG_DEBUG("[SEAT_JOY_BTN] P%u pressed (debounce start)\r\n", idx + 1u);
            }
            break;
        case BTN_STATE_DEBOUNCE:
            if (!pressed) {
                btn_ctx[idx].state = BTN_STATE_IDLE; /* bounce */
            } else if ((now - btn_ctx[idx].tick_debounce) >= SEAT_JOYSTICK_DEBOUNCE_MS) {  /* R3 */
                btn_ctx[idx].tick_press = now;
                btn_ctx[idx].state = BTN_STATE_HELD;
            }
            break;
        case BTN_STATE_HELD:
            if (!pressed) {
                uint32_t dur = now - btn_ctx[idx].tick_press;
                btn_ctx[idx].state = BTN_STATE_IDLE;
                BtnEvent_t evt = (dur >= 1000u) ? BTN_LONG : BTN_SHORT;
                const char *evt_str = (evt == BTN_LONG) ? "LONG" : "SHORT";
                LOG_DEBUG("[SEAT_JOY_BTN] P%u released (%s press, %lu ms)\r\n", idx + 1u, evt_str, dur);
                return evt;
            }
            break;
        default:
            btn_ctx[idx].state = BTN_STATE_IDLE;
            break;
    }
    return BTN_NONE;
}

/* ── Joystick velocity processing ── */
static bool Joystick_VelocityProcess(uint32_t adc_val)
{
    int32_t delta = (int32_t)adc_val - (int32_t)g_seat.joy_center_cal;

    if (delta > -(int32_t)SEAT_JOY_DEADZONE &&
        delta <  (int32_t)SEAT_JOY_DEADZONE) {
        return false; /* joystick in deadzone */
    }

    /* Derive the usable span from the CALIBRATED centre (not the fixed nominal
     * SEAT_JOY_CENTER) and per-direction, so full deflection maps to SEAT_JOY_SPEED_MAX
     * symmetrically even when the measured centre is off-nominal. */
    int32_t half_range = (delta > 0)
        ? ((int32_t)SEAT_JOY_ADC_MAX - (int32_t)g_seat.joy_center_cal) - (int32_t)SEAT_JOY_DEADZONE
        : ((int32_t)g_seat.joy_center_cal) - (int32_t)SEAT_JOY_DEADZONE;
    if (half_range <= 0) half_range = 1;

    int32_t useful_delta = (delta > 0)
        ? (delta - (int32_t)SEAT_JOY_DEADZONE)
        : (delta + (int32_t)SEAT_JOY_DEADZONE);

    static int32_t speed_accum = 0;

    static SeatMode_t last_mode = SEAT_MODE_MANUAL;
    if (g_seat.mode != last_mode) {
        speed_accum = 0;
        last_mode = g_seat.mode;
    }

    int32_t speed = (useful_delta * (int32_t)SEAT_JOY_SPEED_MAX) / half_range;
    if (speed >  (int32_t)SEAT_JOY_SPEED_MAX) speed =  (int32_t)SEAT_JOY_SPEED_MAX;
    if (speed < -(int32_t)SEAT_JOY_SPEED_MAX) speed = -(int32_t)SEAT_JOY_SPEED_MAX;

    speed_accum += speed;
    int32_t deg_delta = speed_accum / 10;
    speed_accum      %= 10;

    if (deg_delta == 0) {
        return true;
    }

    int32_t new_angle = (int32_t)g_seat.current_angle + deg_delta;
    if (new_angle < 0)                              new_angle = 0;
    if (new_angle > (int32_t)SEAT_SERVO_MAX_ANGLE)  new_angle = (int32_t)SEAT_SERVO_MAX_ANGLE;

    if ((uint16_t)new_angle != g_seat.current_angle) {
        g_seat.current_angle = (uint16_t)new_angle;
#if !MEASURE_QUIET
        LOG_DEBUG("[JOY] Angle: %3u deg  (raw=%lu spd=%ld)\r\n",
               g_seat.current_angle,
               (unsigned long)adc_val, speed);
#endif
        Servo_SetAngle(g_seat.current_angle);
    }
    return true;
}

/* ── Servo step toward profile target ── */
static bool Servo_StepTowardTarget(void)
{
    if (g_seat.current_angle == g_seat.target_angle) return true;
    if (g_seat.current_angle < g_seat.target_angle) {
        uint16_t d = g_seat.target_angle - g_seat.current_angle;
        g_seat.current_angle += (d > SEAT_SERVO_RAMP_STEP) ? SEAT_SERVO_RAMP_STEP : d;
    } else {
        uint16_t d = g_seat.current_angle - g_seat.target_angle;
        g_seat.current_angle -= (d > SEAT_SERVO_RAMP_STEP) ? SEAT_SERVO_RAMP_STEP : d;
    }
    Servo_SetAngle(g_seat.current_angle);
    return (g_seat.current_angle == g_seat.target_angle);
}

/* ── Public API ── */

osStatus_t seat_joystick_init(void)
{
    memset(btn_ctx, 0, sizeof(btn_ctx));
    return osOK;
}

osStatus_t seat_joystick_start(void)
{
    if (task_id != NULL) return osErrorResource;

    LOG_DEBUG("[SEAT_JOY] seat_joystick_start() called\r\n");

    const osThreadAttr_t attr = {
        .name       = SEAT_JOYSTICK_TASK_NAME,
        .stack_size = SEAT_JOYSTICK_TASK_STACK_SIZE * 4u,
        .priority   = SEAT_JOYSTICK_TASK_PRIORITY,
    };
    task_id = osThreadNew(seat_joystick_task, NULL, &attr);
    LOG_DEBUG("[SEAT_JOY] osThreadNew returned task_id=%p\r\n", (void*)task_id);
    if (task_id == NULL) {
        Fault_Report(FAULT_SEAT_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           SEAT_JOYSTICK_TASK_PERIOD_MS,
                           SEAT_JOYSTICK_TASK_WCET_US);
    return osOK;
}

osStatus_t seat_joystick_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void seat_joystick_task(void *argument)
{
    (void)argument;
    
    LOG_DEBUG("[SEAT_JOY_TASK] ===== TASK ENTRY POINT =====\r\n");
    
    LOG_DEBUG("[SEAT_JOY_TASK] Starting...\r\n");

    // Auto-calibrate: sample ADC DMA buffer at rest to find true center
    LOG_DEBUG("[SEAT_JOY_TASK] Calibrating joystick center...\r\n");
    uint32_t cal_sum = 0;
    for (int i = 0; i < 32; i++) {
        cal_sum += g_seat_adc_buf[0];
        osDelay(SEAT_JOYSTICK_CAL_DELAY_MS);  /* R3: was osDelay(5) */
    }
    g_seat.joy_center_cal = cal_sum / 32u;
    LOG_DEBUG("[SEAT_JOY_TASK] Calibrated center=%lu\r\n", g_seat.joy_center_cal);
    
    g_seat.current_angle = 90u;
    g_seat.target_angle  = 90u;
    g_seat.mode          = SEAT_MODE_MANUAL;
    Servo_SetAngle(90u);
    
    LOG_DEBUG("[SEAT_JOY_TASK] Init complete, entering loop\r\n");

    for (;;) {
        WCET_START(TASK_SEAT_JOYSTICK);

        /* ── 1. Joystick Control (Manual Mode) ── */
        if (g_seat.mode == SEAT_MODE_MANUAL) {
            uint32_t joy_adc = g_seat_adc_buf[0];
            Joystick_VelocityProcess(joy_adc);
        } else if (g_seat.mode == SEAT_MODE_PROFILE_MOVE) {
            /* ── 2. Profile Recall (Ramp to Target) ── */
            if (Servo_StepTowardTarget()) {
                LOG_DEBUG("[SEAT_JOY_PROF] Profile reached target angle=%u\r\n", g_seat.current_angle);
                g_seat.mode = SEAT_MODE_PROFILE_HOLD;
            }
        }

        /* ── 3. Button Processing ── */
        for (uint8_t i = 0u; i < 3u; i++) {
            BtnEvent_t evt = Button_Update(i);
            if (evt == BTN_SHORT) {
                if (g_seat.profiles[i].valid) {
                    g_seat.target_angle = g_seat.profiles[i].angle_dossier;
                    g_seat.mode         = SEAT_MODE_PROFILE_MOVE;
                    LOG_DEBUG("[SEAT_JOY_BTN] SHORT: P%u pressed -> Load profile dos=%u\r\n",
                           i + 1u, g_seat.target_angle);
                } else {
                    LOG_DEBUG("[SEAT_JOY_BTN] SHORT: P%u pressed (profile EMPTY)\r\n", i + 1u);
                }
            } else if (evt == BTN_LONG) {
                g_seat.flash_pending = true;
                g_seat.flash_idx     = i;
                g_seat.flash_dos     = g_seat.current_angle;
                LOG_DEBUG("[SEAT_JOY_BTN] LONG: P%u pressed -> Save profile dos=%u\r\n",
                       i + 1u, g_seat.flash_dos);
            }
        }

        /* ── 4. Exit HOLD if joystick is moved ── */
        if (g_seat.mode == SEAT_MODE_PROFILE_HOLD) {
            uint32_t raw = g_seat_adc_buf[0];
            int32_t delta = (int32_t)raw - (int32_t)g_seat.joy_center_cal;
            if (delta >  (int32_t)SEAT_JOY_DEADZONE ||
                delta < -(int32_t)SEAT_JOY_DEADZONE) {
                LOG_DEBUG("[SEAT_JOY] Joystick moved in HOLD -> back to MANUAL\r\n");
                g_seat.mode = SEAT_MODE_MANUAL;
            }
        }

        WCET_STOP(TASK_SEAT_JOYSTICK);
        osDelay(SEAT_JOYSTICK_TASK_PERIOD_MS);
    }
}
