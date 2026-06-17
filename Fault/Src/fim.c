/**
 ******************************************************************************
 * @file    : fim.c
 * @brief   : Function Inhibition Manager implementation.
 ******************************************************************************
 */
#include "../Inc/fim.h"
#include "app_log.h"

/* Domains are small integers (FAULT_DOMAIN_* = 0x01..0x07). Index 0 unused. */
#define FIM_MAX_DOMAINS  16u

static volatile uint8_t s_inhibited[FIM_MAX_DOMAINS];

void FiM_Init(void)
{
    for (uint8_t i = 0u; i < FIM_MAX_DOMAINS; ++i) {
        s_inhibited[i] = 0u;
    }
}

void FiM_Inhibit(uint8_t domain)
{
    if (domain < FIM_MAX_DOMAINS && !s_inhibited[domain]) {
        s_inhibited[domain] = 1u;
        LOG_DEBUG("[FiM] Domain 0x%02X INHIBITED\r\n", (unsigned)domain);
    }
}

void FiM_Release(uint8_t domain)
{
    if (domain < FIM_MAX_DOMAINS && s_inhibited[domain]) {
        s_inhibited[domain] = 0u;
        LOG_DEBUG("[FiM] Domain 0x%02X released\r\n", (unsigned)domain);
    }
}

int FiM_IsServiceAllowed(uint8_t domain)
{
    if (domain >= FIM_MAX_DOMAINS) {
        return 1; /* unknown domain -> never inhibited */
    }
    return (s_inhibited[domain] == 0u) ? 1 : 0;
}
