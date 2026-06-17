/**
 ******************************************************************************
 * @file    : watchdog.h
 * @brief   : Watchdog Manager (WdgM-like) — task-liveness supervision + IWDG.
 * @note    : AUTOSAR-inspired EcuM/WdgM mapping (see slide 4/17). A supervisor
 *            task verifies that every registered task keeps "checking in"
 *            (alive counter advances). As long as all do, it refreshes the
 *            hardware IWDG. If any monitored task stalls, it raises a FATAL
 *            fault and stops refreshing — so a hung task triggers a controlled
 *            hardware reset instead of a silent freeze.
 ******************************************************************************
 */
#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdint.h>

/* Max number of tasks that can be supervised. */
#define WDG_MAX_TASKS   8u

/* Invalid id returned when the registry is full. */
#define WDG_INVALID_ID  (-1)

/**
 * @brief Initialise the watchdog manager (clears the liveness registry).
 *        Call once from App_Init() BEFORE any task registers.
 */
void Watchdog_Init(void);

/**
 * @brief Register a task for liveness supervision.
 * @param name  Short label (for diagnostics).
 * @return A handle id to pass to Watchdog_Kick(), or WDG_INVALID_ID if full.
 *         Only register tasks whose period is well below WDG_CHECK_PERIOD_MS.
 */
int Watchdog_RegisterTask(const char *name);

/**
 * @brief "Check in" from a supervised task — call once per task cycle.
 */
void Watchdog_Kick(int id);

/**
 * @brief Start the IWDG and create the supervisor task.
 *        Call at the end of App_Init(), after monitored tasks are created.
 */
void Watchdog_Start(void);

#endif /* WATCHDOG_H */
