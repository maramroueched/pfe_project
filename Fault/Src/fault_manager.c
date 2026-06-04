#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "../Inc/fault_manager.h"
#include "../Inc/fault_codes.h"
#include "../Inc/safe_state.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include "cmsis_os2.h"

/* Simple in-RAM fault storage (ring buffer) */
#define FAULT_HISTORY_SIZE 16

typedef struct {
    unsigned long code;
    unsigned char severity;
    unsigned long tick;
} fault_record_t;

static fault_record_t fault_history[FAULT_HISTORY_SIZE];
static int fault_head = 0;
static unsigned char current_health = 0; /* 0 OK, 1 WARNING, 2 CRITICAL, 3 FATAL */

void fault_manager_init(void)
{
    memset(fault_history, 0, sizeof(fault_history));
    fault_head = 0;
    current_health = 0;
    printf("[FAULT] fault_manager_init\r\n");
}

int fault_report(unsigned long code, unsigned char severity)
{
    fault_record_t *r = &fault_history[fault_head];
    r->code = code;
    r->severity = severity;
    r->tick = (unsigned long)HAL_GetTick();

    /* update head */
    int id = fault_head;
    fault_head = (fault_head + 1) % FAULT_HISTORY_SIZE;

    /* update consolidated health */
    if (severity >= FAULT_SEVERITY_FATAL) {
        current_health = 3;
        SafeState_EnterShutdown();
    }
    else if (severity == FAULT_SEVERITY_CRITICAL) {
        if (current_health < 2) current_health = 2;
        SafeState_EnterDegraded();
    }
    else if (severity == FAULT_SEVERITY_WARNING) {
        if (current_health < 1) current_health = 1;
    }

    printf("[FAULT] report id=%d code=0x%04X sev=%u tick=%lu\r\n", id, (unsigned)code, severity, (unsigned long)r->tick);
    return id;
}

void fault_clear(unsigned long code)
{
    for (int i = 0; i < FAULT_HISTORY_SIZE; ++i) {
        if (fault_history[i].code == code) {
            fault_history[i].code = 0;
            fault_history[i].severity = 0;
            fault_history[i].tick = 0;
        }
    }
    /* recompute health */
    unsigned char max = 0;
    for (int i = 0; i < FAULT_HISTORY_SIZE; ++i) {
        if (fault_history[i].severity > max) max = fault_history[i].severity;
    }
    current_health = max;
}

unsigned char fault_get_health(void)
{
    return current_health;
}
