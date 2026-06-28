#include "../Inc/app_init.h"
#include "../../Config/app_config.h"
#include "../../Drivers/BSP/Inc/bsp_gpio.h"
#include <stdio.h>
#include "app_log.h"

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
#include "../../Core/Inc/can.h"
#include "../../Drivers/BSP/Inc/bsp_can.h"
#include "../../Services/svc_can_reader/svc_can_reader.h"
#endif

#if ENABLE_VSS
#include "../../Services/ECU_VSS/inc/ecu_vss.h"
extern osStatus_t ecu_vss_init(void);
extern osStatus_t ecu_vss_start_tasks(void);
#endif

#if ENABLE_ECS
#include "../../Services/ECU_ECS/inc/ecu_ecs.h"
extern osStatus_t ecu_ecs_init(void);
extern osStatus_t ecu_ecs_start_tasks(void);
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
  LOG_DEBUG("[APP] App_Init start\r\n");
  LOG_DEBUG("[APP] DEBUG: Seat service debug v2.0 loaded - check for "
         "SEAT_JOY_TASK and SEAT_OLED_TASK messages\r\n");

  /* 1) BSP init (GPIO, UART, TIM). Capture statuses now and report them once the
   *    Fault Manager is up (Fault_Report must not run before Fault_Init). */
  int bsp_status = BSP_GPIO_Init();

  HAL_StatusTypeDef can_bsp_status = HAL_OK;
#if ENABLE_CAN
  /* CAN1 hardware RX queue — must exist before svc_can_reader_init(). */
  can_bsp_status = BSP_CAN_Init(&hcan1);
  if (can_bsp_status != HAL_OK) {
    LOG_DEBUG("[APP] BSP_CAN_Init failed\r\n");
  }
#endif

  /* 2) Fault (use application facade Fault_Init) */
#if ENABLE_FAULT_MANAGER
  Fault_Init();

  /* Now that faults can be recorded, surface any early init failure. */
  if (bsp_status != 0) {
    Fault_Report(FAULT_BCM_INIT_FAIL, FAULT_SEVERITY_CRITICAL);
  }
  if (can_bsp_status != HAL_OK) {
    Fault_Report(FAULT_CAN_INIT_FAILED, FAULT_SEVERITY_CRITICAL);
  }
#endif

  /* Watchdog Manager registry must exist before any task registers for liveness
   * supervision (ACM tasks register in their *_init below). */
  Watchdog_Init();

  /* 3) DataBus — must be initialised after Fault and before any SWC init
   *    so that ecu_xxx_init() can safely call DataBus_Write() on startup.
   *    DataBus is foundational: if it fails, nothing can communicate, so this is
   *    a FATAL fault -> SafeState shutdown (controlled IWDG reset). */
  if (DataBus_Init() != DATABUS_OK) {
    LOG_DEBUG("[APP] DataBus_Init FAILED — entering safe state\r\n");
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_DATABUS_INIT_FAIL, FAULT_SEVERITY_FATAL);
#endif
    return; /* unreachable if FATAL shuts down, but explicit */
  }

  /* 4) Power manager */
#if ENABLE_POWER_MANAGER
  if (Power_Init() != 0) {
    LOG_DEBUG("[APP] Power_Init failed\r\n");
  }
#endif

  /* 5) Protocol / comm */
  protocol_init();

  /* 6) Scheduler */
  Scheduler_Init();

  /* 7) ECU / services init (BCM, ACM, SEAT) */
#if ENABLE_BCM
  if (ecu_bcm_init() != osOK) {
    LOG_DEBUG("[APP] ecu_bcm_init failed\r\n");
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_BCM_INIT_FAIL, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    LOG_DEBUG("[APP] ecu_bcm_init ok\r\n");
  }
#endif

#if ENABLE_ACM
  if (ecu_acm_init() != osOK) {
    LOG_DEBUG("[APP] ecu_acm_init failed\r\n");
    /* Safety-critical ECU failed to initialise: record it as CRITICAL so the
     * fault/health system (and FiM) react, instead of silently continuing. */
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_ACM_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    LOG_DEBUG("[APP] ecu_acm_init ok\r\n");
  }
#endif

#if ENABLE_SEAT
  if (ecu_seat_init() != osOK) {
    LOG_DEBUG("[APP] ecu_seat_init failed\r\n");
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_SEAT_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    LOG_DEBUG("[APP] ecu_seat_init ok\r\n");
  }
#endif

#if ENABLE_CAN
  /* CAN service: needs DataBus (producer) and BSP_CAN (queue) ready above. */
  if (svc_can_reader_init() != 0) {
    LOG_DEBUG("[APP] svc_can_reader_init failed\r\n");
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_CAN_INIT_FAILED, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    LOG_DEBUG("[APP] svc_can_reader_init ok\r\n");
  }
#endif

#if ENABLE_VSS
  BSP_ADC2_MutexCreate();   /* Mutex hadc2 partagé ACM+VSS — avant ecu_vss_init */
  if (ecu_vss_init() != osOK) {
    LOG_DEBUG("[APP] ecu_vss_init failed\r\n");
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_VSS_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    LOG_DEBUG("[APP] ecu_vss_init ok\r\n");
  }
#endif

#if ENABLE_ECS
  if (ecu_ecs_init() != osOK) {
    LOG_DEBUG("[APP] ecu_ecs_init failed\r\n");
#if ENABLE_FAULT_MANAGER
    Fault_Report(FAULT_ECS_TASK_CREATE_FAIL, FAULT_SEVERITY_CRITICAL);
#endif
  } else {
    LOG_DEBUG("[APP] ecu_ecs_init ok\r\n");
  }
#endif


}

void App_Start(void) {
    LOG_DEBUG("[APP] App_Start\r\n");

#if ENABLE_BCM
    if (ecu_bcm_start_tasks() != osOK) {
      LOG_DEBUG("[APP] ecu_bcm_start_tasks failed\r\n");
    } else {
      LOG_DEBUG("[APP] ecu_bcm_start_tasks ok\r\n");
    }
#endif

#if ENABLE_ACM
    if (ecu_acm_start_tasks() != osOK) {
      LOG_DEBUG("[APP] ecu_acm_start_tasks failed\r\n");
    } else {
      LOG_DEBUG("[APP] ecu_acm_start_tasks ok\r\n");
    }
#endif

#if ENABLE_SEAT
    if (ecu_seat_start_tasks() != osOK) {
      LOG_DEBUG("[APP] ecu_seat_start_tasks failed\r\n");
    } else {
      LOG_DEBUG("[APP] ecu_seat_start_tasks ok\r\n");
    }
#endif

#if ENABLE_CAN
    if (svc_can_reader_start_tasks() != 0) {
      LOG_DEBUG("[APP] svc_can_reader_start_tasks failed\r\n");
    } else {
      LOG_DEBUG("[APP] svc_can_reader_start_tasks ok\r\n");
    }
#endif

#if ENABLE_VSS
    if (ecu_vss_start_tasks() != osOK) {
      LOG_DEBUG("[APP] ecu_vss_start_tasks failed\r\n");
    } else {
      LOG_DEBUG("[APP] ecu_vss_start_tasks ok\r\n");
    }
#endif

#if ENABLE_ECS
    if (ecu_ecs_start_tasks() != osOK) {
      LOG_DEBUG("[APP] ecu_ecs_start_tasks failed\r\n");
    } else {
      LOG_DEBUG("[APP] ecu_ecs_start_tasks ok\r\n");
    }
#endif

#if defined(ENABLE_STRESS) && ENABLE_STRESS
    /* Synthetic CPU-load tasks — created before Scheduler_Start so they are
     * included in the admission test and the RM/EDF/CBS task set. */
    stress_load_start_tasks();
#endif

    /* 6) Start Scheduler (runs admission test, configures RM/EDF/CBS) */
    if (Scheduler_Start() != 0) {
      LOG_DEBUG("[APP] Scheduler_Start FAILED!\r\n");
    } else {
      LOG_DEBUG("[APP] Scheduler_Start ok\r\n");
    }

    /* Start the Watchdog Manager last: the IWDG begins counting now and the
     * supervisor task will refresh it once the kernel is running, provided every
     * registered (monitored) task keeps checking in. */
    Watchdog_Start();

    LOG_DEBUG("[APP] ===== App_Init() COMPLETE - tasks should now be running "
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
