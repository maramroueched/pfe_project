#include "app_vehicle_profile.h"
#include "../../Config/app_config.h"

vehicle_profile_t App_GetCurrentProfile(void) {
#if defined(VEHICLE_PROFILE_CITADINE)
    return PROFILE_CITADINE;
#elif defined(VEHICLE_PROFILE_SUV_HYBRID)
    return PROFILE_SUV_HYBRID;
#else
    return PROFILE_DEFAULT;
#endif
}

const char* App_GetProfileName(void) {
#if defined(VEHICLE_PROFILE_CITADINE)
    return "CITADINE";
#elif defined(VEHICLE_PROFILE_SUV_HYBRID)
    return "SUV_HYBRID";
#else
    return "DEFAULT";
#endif
}
