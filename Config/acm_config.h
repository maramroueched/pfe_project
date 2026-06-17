/**
 ******************************************************************************
 * @file    : acm_config.h
 * @brief   : Centralised ACM (Airbag Control Module) tuning parameters.
 * @note    : AUTOSAR "ECU Configuration" layer. Safety-critical thresholds for
 *            crash detection and airbag deployment MUST live in Config/ — not
 *            buried in a service header — so they are reviewable in one place
 *            and overridable per vehicle profile. Moved here from ecu_acm.h.
 ******************************************************************************
 */
#ifndef ACM_CONFIG_H
#define ACM_CONFIG_H

/* ============================================================
 * SEUILS ET CONSTANTES DE DÉCISION
 * ============================================================ */
#define ACM_GRAVITY_MS2              9.81f    /* 1 g reference for delta computations */

#define ACM_FSR_THRESHOLD            2000u
#define ACM_PIEZO_THRESHOLD          1000u
#define ACM_PIEZO_DELTA_THRESHOLD    30       /* Delta ADC = choc détecté */

#define ACM_CRASH_THRESHOLD_MS2          3.0f /* delta 3.0 → mag ≥ 12.81 (tape nette) */
#define ACM_SEVERE_CRASH_THRESHOLD_MS2   5.0f /* delta 5.0 → mag ≥ 14.81 (secousse franche) */
#define ACM_CRASH_VALIDATION_COUNT   2u       /* cycles consécutifs pour valider un crash */
#define ACM_CRASH_RETRIGGER_WINDOW_MS 100u    /* fenêtre de chaînage des cycles de validation */
#define ACM_ADC_AVERAGE_COUNT        10u

/* Filtre accéléromètre (IIR passe-bas) */
#define ACM_ACC_FILTER_ALPHA         0.7f

/* Debounce au démarrage (stabilisation rapide, permet la détection de crash) */
#define ACM_STARTUP_DEBOUNCE_MS      50u

/* Délais séquence choc → airbag */
#define ACM_PIEZO_SHOCK_HOLD_MS      100u     /* Durée minimum de choc actif */
#define ACM_LED_CRASH_HOLD_MS        500u     /* LED crash reste allumée 500 ms */
#define ACM_PRETENSIONER_TO_AIRBAG_MS 5000u   /* Délai pretensionneur → airbag */
#define ACM_BUZZER_TOGGLE_MS         500u     /* Période toggle buzzer */

/* Timing comportemental (déplacé de task_priorities.h pour unifier la config ACM) */
#define ACM_SEATBELT_DEBOUNCE_MS     50u      /* Seatbelt switch debounce filter (ms) */
#define ACM_WATCHDOG_TIMEOUT_MS      200u     /* Max sensor silence before safety trip (ms) */

#endif /* ACM_CONFIG_H */
