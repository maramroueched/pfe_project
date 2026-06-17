#ifndef PROFILE_CITADINE_H
#define PROFILE_CITADINE_H

/* City car ("citadine") profile — sportier/quicker reactions.
 * These override the #ifndef-guarded defaults in task_priorities.h because the
 * selected profile is included first (via app_config.h). */

#define VEHICLE_PROFILE_NAME              "citadine"

#define DETECTEUR_PLUIE_ACTIVE_DELAY_MS   800   /* faster wiper sweep */
#define INDICATOR_BLINK_HALF_PERIOD_MS    400   /* quicker turn-signal blink */
#define SEAT_JOY_SPEED_MAX                40u   /* faster seat adjustment */

#endif /* PROFILE_CITADINE_H */
