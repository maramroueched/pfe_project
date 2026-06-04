#include <stdio.h>
#include "../Inc/app_error.h"
#if defined(ENABLE_FAULT_MANAGER) && ENABLE_FAULT_MANAGER
#include "../../Fault/Inc/fault_manager.h"
#endif

void App_ReportError(uint32_t code, const char *msg)
{
    printf("[APP][ERR] code=0x%08lX msg=%s\r\n", (unsigned long)code, msg ? msg : "");
#if defined(ENABLE_FAULT_MANAGER) && ENABLE_FAULT_MANAGER
    Fault_Report(code, 2); /* severity example */
#endif
}
