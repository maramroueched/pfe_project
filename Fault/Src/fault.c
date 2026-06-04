#include <stdio.h>
#include "../Inc/fault.h"
#include "../Inc/fault_codes.h"

void Fault_Init(void)
{
    /* Initialize the internal fault manager */
    fault_manager_init();

    /* Additional application-level registrations can be placed here:
       - register logging hooks
       - publish initial health to monitor service
       - read persisted faults from non-volatile storage
    */
    printf("[FAULT] Fault_Init facade called\r\n");
}

void Fault_Report(unsigned long code, unsigned char severity)
{
    fault_report(code, severity);
}

void Fault_Clear(unsigned long code)
{
    fault_clear(code);
}
