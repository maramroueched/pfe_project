#include <string.h>
#include "app_log.h"
#include <stdint.h>
#include "../Inc/fault_manager.h"
#include "../Inc/fault_codes.h"
#include "../Inc/safe_state.h"
#include "../Inc/fim.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "task.h"        /* taskENTER_CRITICAL — fault_report is called from many tasks */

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
    LOG_DEBUG("[FAULT] fault_manager_init\r\n");
}

int fault_report(unsigned long code, unsigned char severity)
{
    /* fault_report() is called concurrently from many tasks (and the WCET
     * monitor). The ring buffer + head index + health byte are shared, so the
     * read-modify-write below must be atomic. The safe-state reactions and the
     * log are kept OUTSIDE the critical section (they can be slow/blocking). */
    int id;
    unsigned long tick = (unsigned long)HAL_GetTick();

    taskENTER_CRITICAL();
    id = fault_head;
    fault_history[id].code     = code;
    fault_history[id].severity = severity;
    fault_history[id].tick     = tick;
    fault_head = (fault_head + 1) % FAULT_HISTORY_SIZE;

    if (severity >= FAULT_SEVERITY_FATAL) {
        current_health = 3;
    } else if (severity == FAULT_SEVERITY_CRITICAL) {
        if (current_health < 2) current_health = 2;
    } else if (severity == FAULT_SEVERITY_WARNING) {
        if (current_health < 1) current_health = 1;
    }
    taskEXIT_CRITICAL();

    /* React after releasing the lock. */
    if (severity >= FAULT_SEVERITY_FATAL) {
        SafeState_EnterShutdown();
    } else if (severity == FAULT_SEVERITY_CRITICAL) {
        /* FiM: inhibit the faulty service's domain so it stops actuating, while
         * the rest of the system keeps running unaware. Domain = high byte of
         * the fault code (see fault_codes.h). */
        FiM_Inhibit((uint8_t)((code >> 8) & 0xFFu));
        SafeState_EnterDegraded();
    }

    LOG_DEBUG("[FAULT] report id=%d code=0x%04X sev=%u tick=%lu\r\n", id, (unsigned)code, severity, (unsigned long)tick);
    return id;
}

void fault_clear(unsigned long code)
{
    taskENTER_CRITICAL();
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
    taskEXIT_CRITICAL();

    /* Clearing a fault releases its service domain (un-inhibit). */
    FiM_Release((uint8_t)((code >> 8) & 0xFFu));
}

unsigned char fault_get_health(void)
{
    return current_health;
}
