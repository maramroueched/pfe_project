#ifndef PROFILE_SUV_HYBRID_H
#define PROFILE_SUV_HYBRID_H

/* SUV hybrid profile — comfort-biased / slower, smoother reactions.
 * Overrides the #ifndef-guarded defaults in task_priorities.h. */

#define VEHICLE_PROFILE_NAME              "suv_hybrid"

#define DETECTEUR_PLUIE_ACTIVE_DELAY_MS   1200  /* gentler wiper cadence */
#define INDICATOR_BLINK_HALF_PERIOD_MS    500   /* standard blink */
#define SEAT_JOY_SPEED_MAX                20u   /* smoother, slower seat motion */

#endif /* PROFILE_SUV_HYBRID_H */
