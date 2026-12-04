/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : app_freertos.c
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

#include "usb_device.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "app_bridge.h"
#include "board.h"
#include "SafetyCircuit.h"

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

// I'm not sure if this is the right spot
// But gives us a global variable to store the reason for the shutdown
extern ShutDownReason shutdownReason;

/* USER CODE END Variables */
/* Definitions for ControlTask */
osThreadId_t ControlTaskHandle;
const osThreadAttr_t ControlTask_attributes = {
  .name = "ControlTask",
  .priority = (osPriority_t) osPriorityHigh,
  .stack_size = 128 * 4
};
/* Definitions for DataAcquisition */
osThreadId_t DataAcquisitionHandle;
const osThreadAttr_t DataAcquisition_attributes = {
  .name = "DataAcquisition",
  .priority = (osPriority_t) osPriorityAboveNormal,
  .stack_size = 128 * 4
};
/* Definitions for DataLogging */
osThreadId_t DataLoggingHandle;
const osThreadAttr_t DataLogging_attributes = {
  .name = "DataLogging",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 128 * 4
};
/* Definitions for BlinkyTask */
osThreadId_t BlinkyTaskHandle;
const osThreadAttr_t BlinkyTask_attributes = {
  .name = "BlinkyTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 128 * 4
};
/* Definitions for ReadCANLines */
osThreadId_t ReadCANLinesHandle;
const osThreadAttr_t ReadCANLines_attributes = {
  .name = "ReadCANLines",
  .priority = (osPriority_t) osPriorityBelowNormal4,
  .stack_size = 128 * 4
};
/* Definitions for WriteCANLines */
osThreadId_t WriteCANLinesHandle;
const osThreadAttr_t WriteCANLines_attributes = {
  .name = "WriteCANLines",
  .priority = (osPriority_t) osPriorityBelowNormal3,
  .stack_size = 128 * 4
};
/* Definitions for ErrorLoggingTask */
osThreadId_t ErrorLoggingTaskHandle;
const osThreadAttr_t ErrorLoggingTask_attributes = {
  .name = "ErrorLoggingTask",
  .priority = (osPriority_t) osPriorityLow,
  .stack_size = 512 * 4
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartControlTask(void *argument);
void StartTaskDataAcquisition(void *argument);
void StartTaskDataLogging(void *argument);
void StartBlinkyTask(void *argument);
void StartReadCANLines(void *argument);
void StartWriteCANLines(void *argument);
void StartErrorLoggingTask(void *argument);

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
#if defined(FW_BMS)
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of ControlTask */
  ControlTaskHandle = osThreadNew(StartControlTask, NULL, &ControlTask_attributes);

  /* creation of DataAcquisition */
  DataAcquisitionHandle = osThreadNew(StartTaskDataAcquisition, NULL, &DataAcquisition_attributes);

  /* creation of DataLogging */
  DataLoggingHandle = osThreadNew(StartTaskDataLogging, NULL, &DataLogging_attributes);

  /* creation of BlinkyTask */
  BlinkyTaskHandle = osThreadNew(StartBlinkyTask, NULL, &BlinkyTask_attributes);

  /* creation of ReadCANLines */
  ReadCANLinesHandle = osThreadNew(StartReadCANLines, NULL, &ReadCANLines_attributes);

  /* creation of WriteCANLines */
  WriteCANLinesHandle = osThreadNew(StartWriteCANLines, NULL, &WriteCANLines_attributes);

  /* creation of ErrorLoggingTask */
  ErrorLoggingTaskHandle = osThreadNew(StartErrorLoggingTask, NULL, &ErrorLoggingTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
#endif

#if defined(FW_BLINKY)
  BlinkyTaskHandle = osThreadNew(StartBlinkyTask, NULL, &BlinkyTask_attributes);
  if (BlinkyTaskHandle == NULL)
  {
    Error_Handler();
  }
#endif

#if defined(FW_PERIPHERAL_TEST)
  BlinkyTaskHandle = osThreadNew(StartBlinkyTask, NULL, &BlinkyTask_attributes);
  DataAcquisitionHandle = osThreadNew(StartTaskDataAcquisition, NULL, &DataAcquisition_attributes);
  if ((BlinkyTaskHandle == NULL) || (DataAcquisitionHandle == NULL))
  {
    Error_Handler();
  }
#endif

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartControlTask */
/**
 * @brief  Function implementing the ControlTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartControlTask */
void StartControlTask(void *argument)
{
  /* init code for USB_Device */
  MX_USB_Device_Init();
  /* USER CODE BEGIN StartControlTask */
  /* Infinite loop */
  for (;;)
  {
    app_ControlTask();
    osDelay(10); // 10ms step
  }
  /* USER CODE END StartControlTask */
}

/* USER CODE BEGIN Header_StartTaskDataAcquisition */
/**
 * @brief Function implementing the DataAcquisition thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTaskDataAcquisition */
void StartTaskDataAcquisition(void *argument)
{
  /* USER CODE BEGIN StartTaskDataAcquisition */
  /* Infinite loop */
  for (;;)
  {
    app_DataAcquisitionTask();
    osDelay(1);
  }
  /* USER CODE END StartTaskDataAcquisition */
}

/* USER CODE BEGIN Header_StartTaskDataLogging */
/**
 * @brief Function implementing the DataLogging thread.
 * @param argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartTaskDataLogging */
void StartTaskDataLogging(void *argument)
{
  /* USER CODE BEGIN StartTaskDataLogging */
  /* Infinite loop */
  for (;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTaskDataLogging */
}

/* USER CODE BEGIN Header_StartBlinkyTask */
/**
* @brief Function implementing the BlinkyTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartBlinkyTask */
void StartBlinkyTask(void *argument)
{
  /* USER CODE BEGIN StartBlinkyTask */
  /* Infinite loop */
  for (;;)
  {
    board_toggle_led();
    osDelay(500);
  }
  /* USER CODE END StartBlinkyTask */
}

/* USER CODE BEGIN Header_StartReadCANLines */
/**
* @brief Function implementing the ReadCANLines thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartReadCANLines */
void StartReadCANLines(void *argument)
{
  /* USER CODE BEGIN StartReadCANLines */
  /* Infinite loop */
  for (;;)
  {
    app_ReadCANLines();
    osDelay(1);
  }
  /* USER CODE END StartReadCANLines */
}

/* USER CODE BEGIN Header_StartWriteCANLines */
/**
* @brief Function implementing the WriteCANLines thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartWriteCANLines */
void StartWriteCANLines(void *argument)
{
  /* USER CODE BEGIN StartWriteCANLines */
  /* Infinite loop */
  for (;;)
  {
    app_WriteCANLines();
    osDelay(100);
  }
  /* USER CODE END StartWriteCANLines */
}

/* USER CODE BEGIN Header_StartErrorLoggingTask */
/**
* @brief Function implementing the ErrorLoggingTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartErrorLoggingTask */
void StartErrorLoggingTask(void *argument)
{
  /* USER CODE BEGIN StartErrorLoggingTask */
  /* Infinite loop */
  
  // Wait for the flag to start the task.     
    osThreadFlagsWait(
        0x01,
        osFlagsWaitAny,
        osWaitForever
    );
    
  // Get the reason for the shutdown
  ShutDownReason reason = shutdownReason;

  for(;;)
  {

    //Log messages to the CAN Line
    osDelay(1);

  }
  /* USER CODE END StartErrorLoggingTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

