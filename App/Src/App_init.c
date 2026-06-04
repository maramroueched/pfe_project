#include <stdio.h>
#include "../Inc/app_init.h"
#include "../../Config/app_config.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"

/* forward declarations */
extern osStatus_t ecu_bcm_init(void);
extern osStatus_t ecu_bcm_start_tasks(void);

#if ENABLE_FAULT_MANAGER
#include "../../Fault/Inc/fault.h"
#endif

#if ENABLE_POWER_MANAGER
/* Updated path: Power/Inc/ after restructuring (Problème 8) */
#include "../../Power/Inc/power_manager.h"
#endif
#include "../../Protocol/Inc/protocol.h"
#include "../../Scheduler/Inc/scheduler.h"
#include "../../DataBus/Inc/databus.h"

void App_Init(void)
{
    printf("[APP] App_Init start\r\n");

    /* 1) BSP init (GPIO, UART, TIM) */
    BSP_GPIO_Init();

    /* 2) Fault (use application facade Fault_Init) */
#if ENABLE_FAULT_MANAGER
    Fault_Init();
#endif

    /* 3) DataBus — must be initialised after Fault and before any SWC init
     *    so that ecu_xxx_init() can safely call DataBus_Write() on startup. */
    DataBus_Init();

    /* 4) Power manager */
#if ENABLE_POWER_MANAGER
    Power_Init();
#endif

    /* 5) Protocol / comm */
    protocol_init();

    /* 6) Scheduler */
    Scheduler_Init();

    /* 7) ECU / services init (BCM) */
    if (ecu_bcm_init() != osOK) {
        printf("[APP] ecu_bcm_init failed\r\n");
    } else {
        printf("[APP] ecu_bcm_init ok\r\n");
    }
}

void App_Start(void)
{
    printf("[APP] App_Start\r\n");

    if (ecu_bcm_start_tasks() != osOK) {
        printf("[APP] ecu_bcm_start_tasks failed\r\n");
    } else {
        printf("[APP] ecu_bcm_start_tasks ok\r\n");
    }

    /* 6) Start Scheduler (runs admission test, configures RM/EDF/CBS) */
    if (Scheduler_Start() != 0) {
        printf("[APP] Scheduler_Start FAILED!\r\n");
    } else {
        printf("[APP] Scheduler_Start ok\r\n");
    }

    /* démarrages additionnels (protocol tasks, monitor, ...) */
}

void App_EnterSleep(void)
{
#if ENABLE_POWER_MANAGER
    power_request_sleep();
#endif
}

void App_Shutdown(void)
{
#if ENABLE_POWER_MANAGER
    power_request_off();
#endif
}
