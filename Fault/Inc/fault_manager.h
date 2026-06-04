#ifndef FAULT_MANAGER_H
#define FAULT_MANAGER_H

#include "fault_codes.h"

/* Initialize the fault manager (allocate/clear structures, restore history if needed) */
void fault_manager_init(void);

/* Report a fault: returns an id >=0 or -1 on error */
int fault_report(unsigned long code, unsigned char severity);

/* Clear a fault by code */
void fault_clear(unsigned long code);

/* Return a consolidated health level: 0=OK, 1=WARNING, 2=CRITICAL, 3=FATAL */
unsigned char fault_get_health(void);

#endif /* FAULT_MANAGER_H */
