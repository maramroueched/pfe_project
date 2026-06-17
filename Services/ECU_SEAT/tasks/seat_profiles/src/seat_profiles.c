/**
 ******************************************************************************
 * @file    : seat_profiles.c
 * @brief   : SEAT Profiles Task — Conforme R1 & Mesures WCET
 ******************************************************************************
 */

#include <stdio.h>
#include "seat_profiles.h"
#include "../../../src/ecu_seat_internal.h"  /* R2: shared state (g_seat, g_seat_adc_buf) */
#include "app_log.h"                          /* R6: LOG_DEBUG macro */
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include "bsp_flash.h"

/* g_seat and g_seat_adc_buf are declared in ecu_seat_internal.h */

static osThreadId_t task_id = NULL;

/* ── Flash helpers ── */

static void Flash_LoadAll(void)
{
    for (uint8_t i = 0u; i < PROFILE_COUNT; i++) {
        uint32_t addr  = FLASH_ADDR_PROFILES + (uint32_t)i * PROFILE_STRIDE;
        uint32_t dos   = *(volatile uint32_t *)(addr);
        uint32_t ass   = *(volatile uint32_t *)(addr + 4u);
        uint32_t magic = *(volatile uint32_t *)(addr + 8u);

        if (magic == PROFILE_MAGIC && dos <= 180u && ass <= 180u) {
            g_seat.profiles[i].angle_dossier = (uint16_t)dos;
            g_seat.profiles[i].angle_assise  = (uint16_t)ass;
            g_seat.profiles[i].valid         = true;
            LOG_DEBUG("[SEAT_PROF_LOAD] P%u: VALID dos=%lu ass=%lu\r\n", i + 1u, dos, ass);
        } else {
            g_seat.profiles[i].angle_dossier = 90u;
            g_seat.profiles[i].angle_assise  = 90u;
            g_seat.profiles[i].valid         = false;
            LOG_DEBUG("[SEAT_PROF_LOAD] P%u: EMPTY (magic=0x%lx)\r\n", i + 1u, magic);
        }
    }
}

static void Flash_DoSave(uint8_t idx, uint16_t dos, uint16_t ass)
{
    if (idx >= PROFILE_COUNT) return;

    LOG_DEBUG("[SEAT_PROF_SAVE] Starting save P%u: dos=%u ass=%u\r\n", idx + 1u, dos, ass);

    /* Update RAM shadow */
    g_seat.profiles[idx].angle_dossier = dos;
    g_seat.profiles[idx].angle_assise  = ass;
    g_seat.profiles[idx].valid         = true;

    BSP_Flash_Unlock();
    LOG_DEBUG("[SEAT_PROF_SAVE] Flash unlocked\r\n");

    if (BSP_Flash_EraseSector(FLASH_SECTOR_PROFILES) == 0) {
        LOG_DEBUG("[SEAT_PROF_SAVE] ERASE FAILED\r\n");
        Fault_Report(FAULT_SEAT_FLASH_FAIL, FAULT_SEVERITY_WARNING);
        BSP_Flash_Lock();
        return;
    }
    LOG_DEBUG("[SEAT_PROF_SAVE] Flash sector erased\r\n");

    for (uint8_t i = 0u; i < PROFILE_COUNT; i++) {
        uint32_t addr = FLASH_ADDR_PROFILES + (uint32_t)i * PROFILE_STRIDE;
        BSP_Flash_WriteWord(addr, (uint32_t)g_seat.profiles[i].angle_dossier);
        BSP_Flash_WriteWord(addr + 4u, (uint32_t)g_seat.profiles[i].angle_assise);
        BSP_Flash_WriteWord(addr + 8u, g_seat.profiles[i].valid ? PROFILE_MAGIC : 0xFFFFFFFFUL);
        LOG_DEBUG("[SEAT_PROF_SAVE] P%u written: dos=%u ass=%u valid=%u\r\n", 
               i + 1u, g_seat.profiles[i].angle_dossier, 
               g_seat.profiles[i].angle_assise, g_seat.profiles[i].valid);
    }

    BSP_Flash_Lock();
    LOG_DEBUG("[SEAT_PROF_SAVE] Flash locked - save complete for P%u\r\n", idx + 1u);
}

static void LED_Blink_Confirm(void)
{
    for (uint8_t i = 0u; i < 3u; i++) {
        BSP_SEAT_LED_Set(1u);
        osDelay(SEAT_PROFILES_LED_BLINK_MS);  /* R3: was 80u */
        BSP_SEAT_LED_Set(0u);
        osDelay(SEAT_PROFILES_LED_BLINK_MS);  /* R3: was 80u */
    }
}

/* ── Public API ── */

osStatus_t seat_profiles_init(void)
{
    Flash_LoadAll();
    LOG_DEBUG("[SEAT_PROF] Profiles loaded from Flash\r\n");
    return osOK;
}

osStatus_t seat_profiles_start(void)
{
    if (task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name       = SEAT_PROFILES_TASK_NAME,
        .stack_size = SEAT_PROFILES_TASK_STACK_SIZE * 4u,
        .priority   = SEAT_PROFILES_TASK_PRIORITY,
    };
    task_id = osThreadNew(seat_profiles_task, NULL, &attr);
    if (task_id == NULL) {
        Fault_Report(FAULT_SEAT_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }
    Scheduler_RegisterTask((TaskHandle_t)task_id,
                           SEAT_PROFILES_TASK_PERIOD_MS,
                           SEAT_PROFILES_TASK_WCET_US);
    return osOK;
}

osStatus_t seat_profiles_stop(void)
{
    if (task_id == NULL) return osErrorResource;
    if (osThreadTerminate(task_id) != osOK) return osError;
    task_id = NULL;
    return osOK;
}

void seat_profiles_task(void *argument)
{
    (void)argument;
    
    LOG_DEBUG("[SEAT_PROF_TASK] ===== TASK ENTRY POINT =====\r\n");
    
    LOG_DEBUG("[SEAT_PROF_TASK] Starting...\r\n");

    for (;;) {
        WCET_START(TASK_SEAT_PROFILES);
        
        /* Check for deferred Flash save */
        if (g_seat.flash_pending) {
            LOG_DEBUG("[SEAT_PROF_TASK] Processing Flash save for P%u: dos=%u\r\n", 
                   g_seat.flash_idx + 1u, g_seat.flash_dos);
            
            Flash_DoSave(g_seat.flash_idx, g_seat.flash_dos, 90u);
            
            g_seat.flash_pending = false;
            LED_Blink_Confirm();
            
            LOG_DEBUG("[SEAT_PROF_TASK] Flash save complete\r\n");
        }

        /* SWV status display */
        static uint32_t last_print = 0;
        uint32_t now = osKernelGetTickCount();
        if ((now - last_print) >= 1000u) {
            last_print = now;
            seat_debug_print();
        }
        
        WCET_STOP(TASK_SEAT_PROFILES);
        osDelay(SEAT_PROFILES_TASK_PERIOD_MS);
    }
}