/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "../../App/Inc/app_init.h"
#include "../../Scheduler/Inc/wcet_monitor.h"
#include "bsp_uart.h"   /* direct UART for the fault hooks (printf is unsafe after overflow) */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 512 * 4,   /* 2 KB: Metrics_DumpCSV() runs many printf (stack-heavy with newlib) */
  .priority = (osPriority_t) osPriorityBelowNormal, /* Must be < RM task base priority (osPriorityNormal) */
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  App_Init();   /* Initialize BSP, Fault, DataBus, Scheduler, and all ECUs */
  App_Start();  /* Create and register all RTOS tasks, then run RM admission */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  uint32_t tick = 0;
  for(;;)
  {
    osDelay(1000);
    if (++tick >= 5) {        /* dump CSV toutes les 5 s */
        tick = 0;
        Metrics_DumpCSV();
    }
  }
  /* USER CODE END StartDefaultTask */
}
/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* Emit a short message directly over UART2 — used by the fatal hooks where
 * printf's large stack footprint would be unsafe. */
static void rtos_fatal_msg(const char *s)
{
  BSP_UART_Send((const uint8_t *)s, (uint16_t)strlen(s), 100);
}

/* DIAGNOSTIC: called by configASSERT(x) when a FreeRTOS internal check fails.
 * Prints the exact file:line so we can identify the misconfiguration, then
 * halts. Uses direct UART (TXE is hardware-driven, works even with ticks off). */
void vAssertCalled(const char *pcFile, unsigned long ulLine)
{
  char buf[200];
  int n = snprintf(buf, sizeof(buf),
                   "\r\n[ASSERT] FreeRTOS configASSERT failed:\r\n  %s : %lu\r\n",
                   pcFile, ulLine);
  if (n > 0) {
    BSP_UART_Send((const uint8_t *)buf, (uint16_t)n, 200);
  }
  taskDISABLE_INTERRUPTS();
  for (;;) { }
}

/* Called by the kernel (configCHECK_FOR_STACK_OVERFLOW=2) when a task overruns
 * its stack. Names the culprit and halts so it can't corrupt anything further. */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  taskDISABLE_INTERRUPTS();
  rtos_fatal_msg("\r\n[FATAL] STACK OVERFLOW in task: ");
  rtos_fatal_msg(pcTaskName ? pcTaskName : "?");
  rtos_fatal_msg("\r\n  -> increase this task's stack_size.\r\n");
  for (;;) { }
}

/* Called by the kernel (configUSE_MALLOC_FAILED_HOOK=1) when a task/queue
 * allocation cannot be satisfied from the FreeRTOS heap. */
void vApplicationMallocFailedHook(void)
{
  taskDISABLE_INTERRUPTS();
  rtos_fatal_msg("\r\n[FATAL] MALLOC FAILED — FreeRTOS heap exhausted.\r\n"
                 "  -> raise configTOTAL_HEAP_SIZE or shrink task stacks.\r\n");
  for (;;) { }
}

/* USER CODE END Application */

