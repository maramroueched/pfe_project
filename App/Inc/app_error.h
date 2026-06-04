#ifndef APP_ERROR_H
#define APP_ERROR_H

#include <stdint.h>

void App_ReportError(uint32_t code, const char *msg);

#endif
