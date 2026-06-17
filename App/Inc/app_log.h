/**
 ******************************************************************************
 * @file    : app_log.h
 * @brief   : Debug logging macro — R6 compliance
 * @note    : All service debug output must use LOG_DEBUG() instead of printf()
 *            directly. Set APP_DEBUG_PRINTF=0 in app_config.h to silence all
 *            debug traces in release builds without touching service code.
 ******************************************************************************
 */

#ifndef APP_LOG_H
#define APP_LOG_H

#include <stdio.h>
#include "app_config.h"

#if APP_DEBUG_PRINTF
  /** Debug trace — compiled out when APP_DEBUG_PRINTF == 0 */
  #define LOG_DEBUG(fmt, ...)  printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_DEBUG(fmt, ...)  ((void)0)
#endif

#endif /* APP_LOG_H */
