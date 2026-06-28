/**
 ******************************************************************************
 * @file    : vss_task.c
 * @brief   : ECU_VSS Task — Pipeline complet de calcul de vitesse véhicule
 *
 * Architecture pipeline (exécutée toutes les 20 ms) :
 *
 *   1. Lecture ADC (PA5 / ADC1_IN5 / potentiomètre)
 *   2. Validation ADC (court-circuit, capteur ouvert, variation brusque)
 *   3. Moyenne glissante 64 échantillons
 *   4. Filtre IIR (α = 0.15)
 *   5. Conversion → vitesse km/h
 *   6. Calcul accélération longitudinale (m/s²)
 *   7. Détection d'événements (harsh braking / accel / overspeed)
 *   8. Estimation distance cumulée (m)
 *   9. Estimation énergie cinétique (J) : E = ½mv²
 *  10. Historique 100 points + statistiques glissantes (moy, max, min, σ)
 *  11. Publication DataBus (10 signaux)
 *
 * @note WCET cible : 2 à 5 ms sur STM32F407 @ 168 MHz
 *       Ce WCET élevé est intentionnel pour justifier un budget CBS séparé
 *       et rendre les effets de l'ordonnancement CBS visibles.
 ******************************************************************************
 */

#include <stdio.h>
#include <math.h>
#include <string.h>
#include "vss_task.h"
#include "app_log.h"
#include "task_priorities.h"
#include "scheduler.h"
#include "fault.h"
#include "fault_codes.h"
#include "databus.h"
#include "watchdog.h"
#include "signals.h"
#include "bsp_gpio.h"
/* ============================================================
 * HANDLES PRIVÉS
 * ============================================================ */
static osThreadId_t s_task_id = NULL;
static int          s_wdg_id  = WDG_INVALID_ID;

/* ============================================================
 * DONNÉES CALCULÉES (accès via vss_task_get_data())
 * =========================================================== */
static VSS_Data_t s_vss_data = {0};

/* ============================================================
 * BUFFERS INTERNES
 * ============================================================ */

/* 3. Moyenne glissante — buffer circulaire 64 échantillons */
static uint16_t s_ma_buf[VSS_MA_SIZE]  = {0};
static uint32_t s_ma_index             = 0u;
static uint32_t s_ma_sum               = 0u;
static uint8_t  s_ma_filled            = 0u;   /* 1 quand buffer plein */

/* 4. Filtre IIR */
static float    s_iir_prev             = 0.0f;

/* 10. Historique vitesses 100 points (buffer circulaire) */
static float    s_hist[VSS_HISTORY_SIZE]  = {0};
static uint32_t s_hist_index              = 0u;
static uint32_t s_hist_count              = 0u;  /* nb valeurs valides */
static uint32_t s_stats_cycle_counter     = 0u;

/* Dernière valeur ADC valide (pour stuck-sensor détection) */
static uint16_t s_last_valid_adc          = 0u;
/* Dernier ADC lu (pour détecter les sauts brusques) */
static float    s_last_speed_for_jump     = 0.0f;

/* ============================================================
 * ÉTAPES DU PIPELINE
 * ============================================================ */


/* ── Étape 3 : Moyenne glissante 64 échantillons ─────────────────────────── */
static float vss_moving_average(uint16_t new_sample)
{
    /* Soustraction de l'ancienne valeur sortante */
    s_ma_sum -= s_ma_buf[s_ma_index];
    /* Insertion de la nouvelle valeur */
    s_ma_buf[s_ma_index] = new_sample;
    s_ma_sum += new_sample;
    /* Avance de l'index circulaire */
    s_ma_index = (s_ma_index + 1u) % VSS_MA_SIZE;
    if (!s_ma_filled && s_ma_index == 0u) {
        s_ma_filled = 1u;
    }
    uint32_t count = s_ma_filled ? VSS_MA_SIZE : (s_ma_index == 0u ? VSS_MA_SIZE : s_ma_index);
    return (float)s_ma_sum / (float)count;
}

/* ── Étape 4 : Filtre IIR ─────────────────────────────────────────────────── */
static float vss_iir_filter(float raw)
{
    /* V_filt = α * V_raw + (1-α) * V_filt_prev */
    float filtered = VSS_IIR_ALPHA * raw + (1.0f - VSS_IIR_ALPHA) * s_iir_prev;
    s_iir_prev = filtered;
    return filtered;
}

/* ── Étape 5 : Conversion ADC → vitesse km/h ──────────────────────────────── */
static float vss_adc_to_kmh(float adc_value)
{
    /* Câblage LA42DWQ : pin1=VCC, pin2=wiper→PA5, pin3=GND.
     * Position 0 (bouton min) → wiper près de VCC → ADC ≈ 4095 → 0 km/h
     * Position 10 (bouton max) → wiper près de GND → ADC ≈ 0   → 130 km/h
     * Formule inversée : speed = (MAX - ADC) / MAX × V_MAX             */
    float inverted = (float)VSS_ADC_MAX - adc_value;
    if (inverted < 0.0f) inverted = 0.0f;
    return (inverted / (float)VSS_ADC_MAX) * VSS_SPEED_MAX_KMH;
}

/* ── Étape 10 : Mise à jour historique + calcul statistiques Welford ───────── */
static void vss_update_history_and_stats(float speed_kmh)
{
    /* Enregistrement dans le buffer circulaire */
    s_hist[s_hist_index] = speed_kmh;
    s_hist_index = (s_hist_index + 1u) % VSS_HISTORY_SIZE;
    if (s_hist_count < VSS_HISTORY_SIZE) {
        s_hist_count++;
    }

    s_stats_cycle_counter++;

    /* Calcul des stats toutes les VSS_STATS_EVERY_N_CYCLES itérations (≈ 1 s) */
    if (s_stats_cycle_counter < VSS_STATS_EVERY_N_CYCLES) {
        return;
    }
    s_stats_cycle_counter = 0u;

    if (s_hist_count == 0u) return;

    /* Parcours du buffer pour moy, min, max */
    float sum   = 0.0f;
    float vmax  = s_hist[0];
    float vmin  = s_hist[0];
    uint32_t n  = s_hist_count;

    for (uint32_t i = 0u; i < n; i++) {
        sum += s_hist[i];
        if (s_hist[i] > vmax) vmax = s_hist[i];
        if (s_hist[i] < vmin) vmin = s_hist[i];
    }
    float mean = sum / (float)n;

    /* Variance par algorithme de Welford (précision numérique) */
    float variance = 0.0f;
    for (uint32_t i = 0u; i < n; i++) {
        float diff = s_hist[i] - mean;
        variance += diff * diff;
    }
    variance /= (float)n;

    s_vss_data.avg_speed_kmh    = mean;
    s_vss_data.max_speed_kmh    = vmax;
    s_vss_data.min_speed_kmh    = vmin;
    s_vss_data.stddev_speed_kmh = sqrtf(variance);
}

/* ── Étape 11 : Publication DataBus ──────────────────────────────────────── */
static void vss_publish_databus(void)
{
    signal_value_t sv;

    /* Vitesse brute (×10 pour garder 1 décimale en entier) */
    sv.u16 = (uint16_t)(s_vss_data.speed_raw_kmh * 10.0f);
    DataBus_Write(SIGNAL_VSS_SPEED_RAW, &sv);

    /* Vitesse filtrée */
    sv.u16 = (uint16_t)(s_vss_data.speed_filtered_kmh * 10.0f);
    DataBus_Write(SIGNAL_VSS_SPEED_FILTERED, &sv);

    /* Accélération (m/s² × 100, signé) */
    sv.s16 = (int16_t)(s_vss_data.acceleration_ms2 * 100.0f);
    DataBus_Write(SIGNAL_VSS_ACCELERATION, &sv);

    /* Distance cumulée (m × 10) */
    sv.u32 = (uint32_t)(s_vss_data.distance_m * 10.0f);
    DataBus_Write(SIGNAL_VSS_DISTANCE, &sv);

    /* Énergie cinétique (J, entier) */
    sv.u32 = (uint32_t)s_vss_data.kinetic_energy_J;
    DataBus_Write(SIGNAL_VSS_KINETIC_ENERGY, &sv);

    /* Flags */
    sv.u8 = s_vss_data.high_speed_flag;
    DataBus_Write(SIGNAL_VSS_HIGH_SPEED_FLAG, &sv);

    sv.u8 = s_vss_data.harsh_braking_flag;
    DataBus_Write(SIGNAL_VSS_HARSH_BRAKING, &sv);

    sv.u8 = s_vss_data.sensor_fault_flag;
    DataBus_Write(SIGNAL_VSS_SENSOR_FAULT, &sv);

    /* Statistiques */
    sv.u16 = (uint16_t)(s_vss_data.avg_speed_kmh * 10.0f);
    DataBus_Write(SIGNAL_VSS_AVG_SPEED, &sv);

    sv.u16 = (uint16_t)(s_vss_data.max_speed_kmh * 10.0f);
    DataBus_Write(SIGNAL_VSS_MAX_SPEED, &sv);

    /* Rétrocompatibilité ACM : écrire aussi SIGNAL_ACM_VEHICLE_SPEED */
    sv.u16 = (uint16_t)(s_vss_data.speed_filtered_kmh * 10.0f);
    DataBus_Write(SIGNAL_ACM_VEHICLE_SPEED, &sv);
}

/* ============================================================
 * CORPS DE LA TÂCHE — Pipeline complet
 * ============================================================ */
void vss_task_fn(void *argument)
{
    (void)argument;

    /* dt fixe = période tâche en secondes */
    const float dt_s = (float)VSS_TASK_PERIOD_MS / 1000.0f;

    for (;;) {
        /* ── Mesure WCET : début ───────────────────────────────────── */
        WCET_START(TASK_VSS);
        Watchdog_Kick(s_wdg_id);

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 1 — Lecture ADC brute (PA5 / ADC1_IN5)
         * ═════════════════════════════════════════════════════════ */
        uint16_t raw_adc = BSP_VSS_ADC_Read();

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 2 — Validation ADC
         * Trois types d'anomalies détectées :
         *   a) Capteur ouvert : ADC < seuil bas
         *   b) Court-circuit   : ADC > seuil haut
         *   c) Variation brutale : saut > VSS_JUMP_THRESHOLD_KMH km/h
         * ═════════════════════════════════════════════════════════ */
        uint8_t adc_valid = 1u;

        if (raw_adc == VSS_ADC_INVALID) {
            /* Erreur de lecture hardware */
            adc_valid = 0u;
            s_vss_data.sensor_fault_flag = 1u;
            s_vss_data.fault_count++;
        } else if (raw_adc < VSS_ADC_OPEN_THRESHOLD) {
            /* Potentiomètre débranché ou coupure */
            adc_valid = 0u;
            if (s_vss_data.sensor_fault_flag == 0u) {
                Fault_Report(FAULT_VSS_SENSOR_OPEN, FAULT_SEVERITY_WARNING);
                LOG_VSS("[VSS] FAULT: capteur ouvert (ADC=%u)\r\n", raw_adc);
            }
            s_vss_data.sensor_fault_flag = 1u;
            s_vss_data.fault_count++;
        } else if (raw_adc > VSS_ADC_SHORT_THRESHOLD) {
            /* Court-circuit */
            adc_valid = 0u;
            if (s_vss_data.sensor_fault_flag == 0u) {
                Fault_Report(FAULT_VSS_SENSOR_SHORT, FAULT_SEVERITY_WARNING);
                LOG_VSS("[VSS] FAULT: court-circuit (ADC=%u)\r\n", raw_adc);
            }
            s_vss_data.sensor_fault_flag = 1u;
            s_vss_data.fault_count++;
        } else {
            /* ADC dans la plage valide — vérifier saut brusque */
            float speed_candidate = vss_adc_to_kmh((float)raw_adc);
            float jump = speed_candidate - s_last_speed_for_jump;
            if (jump < 0.0f) jump = -jump;

            if ((s_vss_data.cycle_count > 5u) && (jump > VSS_JUMP_THRESHOLD_KMH)) {
                /* Variation trop brusque → probable parasites */
                Fault_Report(FAULT_VSS_JUMP_DETECTED, FAULT_SEVERITY_WARNING);
                LOG_VSS("[VSS] FAULT: saut brusque %.1f km/h\r\n", (double)jump);
                adc_valid = 0u;
                s_vss_data.fault_count++;
                /* On garde l'ancienne valeur — pas de mise à jour */
            } else {
                s_last_valid_adc        = raw_adc;
                s_last_speed_for_jump   = speed_candidate;
                s_vss_data.sensor_fault_flag = 0u;
            }
        }

        /* Si ADC invalide, on utilise la dernière valeur connue */
        uint16_t adc_to_process = adc_valid ? raw_adc : s_last_valid_adc;

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 3 — Moyenne glissante 64 échantillons
         * ═════════════════════════════════════════════════════════ */
        float ma_result = vss_moving_average(adc_to_process);

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 4 — Filtre IIR
         * V_filt = α * V_avg + (1-α) * V_filt_prev
         * ═════════════════════════════════════════════════════════ */
        float iir_result = vss_iir_filter(ma_result);

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 5 — Conversion → vitesse km/h
         * ═════════════════════════════════════════════════════════ */
        float speed_raw_kmh      = vss_adc_to_kmh(ma_result);
        float speed_filtered_kmh = vss_adc_to_kmh(iir_result);
        /* Deadband : sous 2 km/h on considère le véhicule à l'arrêt */
        if (speed_raw_kmh < VSS_MIN_DISPLAY_KMH)      speed_raw_kmh = 0.0f;
        if (speed_filtered_kmh < VSS_MIN_DISPLAY_KMH) speed_filtered_kmh = 0.0f;

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 6 — Calcul accélération longitudinale
         * a = (v_now - v_prev) / dt    [m/s²]
         * Conversion km/h → m/s : ÷ 3.6
         * ═════════════════════════════════════════════════════════ */
        float speed_ms    = speed_filtered_kmh / 3.6f;
        float speed_prev_ms = s_vss_data.speed_prev_kmh / 3.6f;
        float acceleration = (speed_ms - speed_prev_ms) / dt_s;

        s_vss_data.speed_raw_kmh      = speed_raw_kmh;
        s_vss_data.speed_filtered_kmh = speed_filtered_kmh;
        s_vss_data.acceleration_ms2   = acceleration;
        s_vss_data.speed_prev_kmh     = speed_filtered_kmh;

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 7 — Détection d'événements
         * ═════════════════════════════════════════════════════════ */
        /* Survitesse */
        s_vss_data.high_speed_flag = (speed_filtered_kmh > VSS_OVERSPEED_KMH) ? 1u : 0u;

        /* Freinage brusque : seuil adaptatif selon la vitesse */
        float brake_threshold = (speed_filtered_kmh > 30.0f) ? -8.0f : -15.0f;
        s_vss_data.harsh_braking_flag = (acceleration < brake_threshold) ? 1u : 0u;

        /* Accélération forte */
        s_vss_data.harsh_accel_flag = (acceleration > VSS_HARSH_ACCEL_MS2) ? 1u : 0u;

        /* Log événements significatifs */
        if (s_vss_data.harsh_braking_flag) {
            LOG_VSS("[VSS] EVENT: freinage brusque a=%.2f m/s2\r\n",
                      (double)acceleration);
        }
        if (s_vss_data.high_speed_flag) {
            LOG_VSS("[VSS] EVENT: survitesse v=%.1f km/h\r\n",
                      (double)speed_filtered_kmh);
        }

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 8 — Estimation distance parcourue
         * d += v [m/s] * dt [s]
         * ═════════════════════════════════════════════════════════ */
        s_vss_data.distance_m += speed_ms * dt_s;

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 9 — Estimation énergie cinétique
         * E = ½ * m * v²   (m = VSS_VEHICLE_MASS_KG = 1000 kg)
         * ═════════════════════════════════════════════════════════ */
        s_vss_data.kinetic_energy_J = 0.5f * VSS_VEHICLE_MASS_KG * speed_ms * speed_ms;

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 10 — Historique + statistiques
         * Calcul de moy, max, min, écart-type sur les 100 dernières
         * vitesses. Recalculé toutes les VSS_STATS_EVERY_N_CYCLES iter.
         * ═════════════════════════════════════════════════════════ */
        vss_update_history_and_stats(speed_filtered_kmh);

        /* ═══════════════════════════════════════════════════════════
         * ÉTAPE 11 — Publication DataBus (10 signaux)
         * ═════════════════════════════════════════════════════════ */
        vss_publish_databus();

        /* Compteur de cycles */
        s_vss_data.cycle_count++;

        /* Log périodique (toutes les 2 s = 100 cycles) */
#if !defined(MEASURE_QUIET) || !MEASURE_QUIET
        if (s_vss_data.cycle_count % 100u == 0u) {
            LOG_VSS("[VSS] v_raw=%.2f v_filt=%.2f a=%.2f d=%.2f"
                      " Ek=%.0f avg=%.2f max=%.2f sd=%.2f"
                      " fault=%u HS=%u HB=%u\r\n",
                      (double)s_vss_data.speed_raw_kmh,
                      (double)s_vss_data.speed_filtered_kmh,
                      (double)s_vss_data.acceleration_ms2,
                      (double)s_vss_data.distance_m,
                      (double)s_vss_data.kinetic_energy_J,
                      (double)s_vss_data.avg_speed_kmh,
                      (double)s_vss_data.max_speed_kmh,
                      (double)s_vss_data.stddev_speed_kmh,
                      s_vss_data.sensor_fault_flag,
                      s_vss_data.high_speed_flag,
                      s_vss_data.harsh_braking_flag);
        }
#endif

        /* ── Mesure WCET : fin ─────────────────────────────────────── */
        WCET_STOP(TASK_VSS);

        /* Attendre jusqu'à la prochaine période */
        osDelay(VSS_TASK_PERIOD_MS);
    }
}

/* ============================================================
 * API INTERNE
 * ============================================================ */

osStatus_t vss_task_init(void)
{
    memset(&s_vss_data, 0, sizeof(s_vss_data));
    memset(s_ma_buf,    0, sizeof(s_ma_buf));
    memset(s_hist,      0, sizeof(s_hist));
    s_ma_index  = 0u;
    s_ma_sum    = 0u;
    s_ma_filled = 0u;
    s_iir_prev  = 0.0f;
    s_hist_index = 0u;
    s_hist_count = 0u;
    s_stats_cycle_counter = 0u;
    s_last_valid_adc      = 0u;
    s_last_speed_for_jump = 0.0f;
    return osOK;
}

osStatus_t vss_task_start(void)
{
    if (s_task_id != NULL) return osErrorResource;

    const osThreadAttr_t attr = {
        .name       = VSS_TASK_NAME,
        .stack_size = VSS_TASK_STACK_SIZE,
        .priority   = VSS_TASK_PRIORITY,
    };
    s_task_id = osThreadNew(vss_task_fn, NULL, &attr);
    if (s_task_id == NULL) {
        Fault_Report(FAULT_VSS_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
        return osError;
    }

    Scheduler_RegisterTask((TaskHandle_t)s_task_id,
                           VSS_TASK_PERIOD_MS,
                           VSS_TASK_WCET_US);

    s_wdg_id = Watchdog_RegisterTask("ECU_VSS");

    LOG_VSS("[VSS] Task created, period=%ums, wcet_budget=%uus\r\n",
              (unsigned)VSS_TASK_PERIOD_MS, (unsigned)VSS_TASK_WCET_US);
    return osOK;
}

osStatus_t vss_task_stop(void)
{
    if (s_task_id == NULL) return osErrorResource;
    if (osThreadTerminate(s_task_id) != osOK) return osError;
    s_task_id = NULL;
    return osOK;
}

const VSS_Data_t *vss_task_get_data(void)
{
    return &s_vss_data;
}
