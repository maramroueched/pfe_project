#ifndef APP_VEHICLE_PROFILE_H
#define APP_VEHICLE_PROFILE_H

#include <stdint.h>

typedef enum {
    PROFILE_CITADINE,
    PROFILE_SUV_HYBRID,
    PROFILE_DEFAULT
} vehicle_profile_t;

vehicle_profile_t App_GetCurrentProfile(void);
const char* App_GetProfileName(void);

#endif
