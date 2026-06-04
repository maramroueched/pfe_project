#ifndef FAULT_H
#define FAULT_H

#include "fault_manager.h"

/* Application-level facade for fault system */
void Fault_Init(void);
void Fault_Report(unsigned long code, unsigned char severity);
void Fault_Clear(unsigned long code);

#endif /* FAULT_H */
