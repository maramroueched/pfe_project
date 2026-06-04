#ifndef DETECTEUR_DE_PLUIE_H
#define DETECTEUR_DE_PLUIE_H

#include "stm32f4xx_hal.h"
#include "cmsis_os2.h"

/* API */
osStatus_t detecteur_de_pluie_init(void);
osStatus_t detecteur_de_pluie_start(void);
osStatus_t detecteur_de_pluie_stop(void);
void detecteur_de_pluie_task(void *argument);

#endif /* DETECTEUR_DE_PLUIE_H */