/**
 ******************************************************************************
 * @file    : app_log.h
 * @brief   : Debug logging macros — per-service filtering
 * @note    : Use LOG_DEBUG() for generic output, or LOG_BCM / LOG_ACM /
 *            LOG_SEAT / LOG_VSS / LOG_SCHED / LOG_APP for per-service
 *            filtering. Control each via app_config.h flags.
 *            Set APP_DEBUG_PRINTF=0 to silence everything globally.
 ******************************************************************************
 */

#ifndef APP_LOG_H
#define APP_LOG_H

#include <stdio.h>
#include "app_config.h"

/* ── Global master switch ──────────────────────────────────────────────── */
#if APP_DEBUG_PRINTF && APP_LOG_GENERIC
  #define LOG_DEBUG(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_DEBUG(fmt, ...)   ((void)0)
#endif

/* ── Per-service macros ────────────────────────────────────────────────── *
 * Each expands to printf() only if both the global switch AND the          *
 * per-service switch are enabled. Turn a service off in app_config.h.      */

#if APP_DEBUG_PRINTF && APP_LOG_BCM
  #define LOG_BCM(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_BCM(fmt, ...)   ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_ACM
  #define LOG_ACM(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_ACM(fmt, ...)   ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_SEAT
  #define LOG_SEAT(fmt, ...)  printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_SEAT(fmt, ...)  ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_VSS
  #define LOG_VSS(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_VSS(fmt, ...)   ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_SCHED
  #define LOG_SCHED(fmt, ...) printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_SCHED(fmt, ...) ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_APP
  #define LOG_APP(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_APP(fmt, ...)   ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_WDG
  #define LOG_WDG(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_WDG(fmt, ...)   ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_FAULT
  #define LOG_FAULT(fmt, ...) printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_FAULT(fmt, ...) ((void)0)
#endif

#if APP_DEBUG_PRINTF && APP_LOG_ECS
  #define LOG_ECS(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
  #define LOG_ECS(fmt, ...)   ((void)0)
#endif

#endif /* APP_LOG_H */
