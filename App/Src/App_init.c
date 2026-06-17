#include "../Inc/app_init.h"
#include "../../Config/app_config.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include <stdio.h>

/* forward declarations */
#if ENABLE_BCM
extern osStatus_t ecu_bcm_init(void);
extern osStatus_t ecu_bcm_start_tasks(void);
#endif

#if ENABLE_ACM
extern osStatus_t ecu_acm_init(void);
extern osStatus_t ecu_acm_start_tasks(void);
#endif

#if ENABLE_SEAT
extern osStatus_t ecu_seat_init(void);
extern osStatus_t ecu_seat_start_tasks(void);
#endif

#if ENABLE_CAN
#include "../../Drivers/BSP/Inc/bsp_can.h"
#include "../../Services/svc_can_reader/svc_can_reader.h"
#endif



#if ENABLE_FAULT_MANAGER
#include "../../Fault/Inc/fault.h"
#include "../../Fault/Inc/fault_codes.h"
#endif

#if ENABLE_POWER_MANAGER
/* Updated path: Power/Inc/ after restructuring (Problème 8) */
#include "../../Power/Inc/power_manager.h"
#endif
#include "../../Power/Inc/watchdog.h"
#include "../../DataBus/Inc/databus.h"
#include "../../Protocol/Inc/protocol.h"
#include "../../Scheduler/Inc/scheduler.h"

#if defined(ENABLE_STRESS) && ENABLE_STRESS
#include "../../Scheduler/Inc/stress_load.h"
#endif

void App_Init(void) {
  printf("[APP] App_Init start\r\n");
  printf("[APP] DEBUG: Seat service debug v2.0 loaded - check for "
         "SEAT_JOY_TASK and SEAT_OLED_TASK messages\r\n");

  /* 1) BSP init (GPIO, UART, TIM) */
  BSP_GPIO_Init();

#if ENABLE_CAN
  /* CAN transport (RX frame queue) must exist before svc_can_reader_init(). */
  if (BSP_CAN_Init() != 0) {
    printf("[APP] BSP_CAN_Init failed\r\n");
  }
#endif

  /* 2) Fault (use application facade Fault_Init) */
#if ENABLE_FAULT_MANAGER
  Fault_Init();
#endif

  /* Watchdog Manager registry must exist before any task registers for liveness
   * supervision (ACM tasks register in their *_init below). */
  Watchdog_Init();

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

  /* 7) ECU / services init (BCM, ACM, SEAT) */
#if ENABLE_BCM
  if (ecu_bcm_init() != osOK) {
    printf("[APP] ecu_bcm_init failed\r\n");
  } else {
    printf("[APP] ecu_bcm_init ok\r\n");
  }
#endif

#if ENABLE_ACM
  if (ecu_acm_init() != osOK) {
    printf("[APP] ecu_acm_init failed\r\n");
    /* Safety-critical ECU failed to initialise: record it as CRITICAL so the
     * fault/health system (and FiM) react, instead of silently continuing. */
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_ACM_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    printf("[APP] ecu_acm_init ok\r\n");
  }
#endif

#if ENABLE_SEAT
  if (ecu_seat_init() != osOK) {
    printf("[APP] ecu_seat_init failed\r\n");
  } else {
    printf("[APP] ecu_seat_init ok\r\n");
  }
#endif

#if ENABLE_CAN
  /* CAN service: needs DataBus (producer) and BSP_CAN (queue) ready above. */
  if (svc_can_reader_init() != 0) {
    printf("[APP] svc_can_reader_init failed\r\n");
  } else {
    printf("[APP] svc_can_reader_init ok\r\n");
  }
#endif


}

void App_Start(void) {
    printf("[APP] App_Start\r\n");

#if ENABLE_BCM
    if (ecu_bcm_start_tasks() != osOK) {
      printf("[APP] ecu_bcm_start_tasks failed\r\n");
    } else {
      printf("[APP] ecu_bcm_start_tasks ok\r\n");
    }
#endif

#if ENABLE_ACM
    if (ecu_acm_start_tasks() != osOK) {
      printf("[APP] ecu_acm_start_tasks failed\r\n");
    } else {
      printf("[APP] ecu_acm_start_tasks ok\r\n");
    }
#endif

#if ENABLE_SEAT
    if (ecu_seat_start_tasks() != osOK) {
      printf("[APP] ecu_seat_start_tasks failed\r\n");
    } else {
      printf("[APP] ecu_seat_start_tasks ok\r\n");
    }
#endif

#if ENABLE_CAN
    if (svc_can_reader_start_tasks() != 0) {
      printf("[APP] svc_can_reader_start_tasks failed\r\n");
    } else {
      printf("[APP] svc_can_reader_start_tasks ok\r\n");
    }
#endif



#if defined(ENABLE_STRESS) && ENABLE_STRESS
    /* Synthetic CPU-load tasks — created before Scheduler_Start so they are
     * included in the admission test and the RM/EDF/CBS task set. */
    stress_load_start_tasks();
#endif

    /* 6) Start Scheduler (runs admission test, configures RM/EDF/CBS) */
    if (Scheduler_Start() != 0) {
      printf("[APP] Scheduler_Start FAILED!\r\n");
    } else {
      printf("[APP] Scheduler_Start ok\r\n");
    }

    /* Start the Watchdog Manager last: the IWDG begins counting now and the
     * supervisor task will refresh it once the kernel is running, provided every
     * registered (monitored) task keeps checking in. */
    Watchdog_Start();

    printf("[APP] ===== App_Init() COMPLETE - tasks should now be running "
           "=====\r\n");

    /* démarrages additionnels (protocol tasks, monitor, ...) */
  }

  void App_EnterSleep(void) {
#if ENABLE_POWER_MANAGER
    power_request_sleep();
#endif
  }

  void App_Shutdown(void) {
#if ENABLE_POWER_MANAGER
    power_request_off();
#endif
  }
