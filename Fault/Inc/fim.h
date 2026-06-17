/**
 ******************************************************************************
 * @file    : fim.h
 * @brief   : Function Inhibition Manager (FiM-like, AUTOSAR-inspired).
 * @note    : Lets the Fault Manager disable ("inhibit") a faulty service so it
 *            stops actuating, WITHOUT the other services knowing or changing.
 *            A service simply asks FiM_IsServiceAllowed(domain) at the top of
 *            its cycle and skips its actuation when inhibited.
 *
 *            Inhibition is keyed by fault DOMAIN (FAULT_DOMAIN_* in
 *            fault_codes.h): a CRITICAL fault in a domain inhibits that domain;
 *            clearing the fault releases it. FATAL faults bypass FiM (they go
 *            straight to safe-state shutdown).
 ******************************************************************************
 */
#ifndef FIM_H
#define FIM_H

#include <stdint.h>

/** Reset all inhibitions (call from Fault_Init). */
void FiM_Init(void);

/** Inhibit a service domain (called by the Fault Manager on CRITICAL faults). */
void FiM_Inhibit(uint8_t domain);

/** Release a previously inhibited domain. */
void FiM_Release(uint8_t domain);

/**
 * @brief  Query whether a service domain may run its actuation this cycle.
 * @param  domain  one of FAULT_DOMAIN_* (fault_codes.h)
 * @return 1 if allowed (not inhibited), 0 if inhibited.
 */
int FiM_IsServiceAllowed(uint8_t domain);

#endif /* FIM_H */
