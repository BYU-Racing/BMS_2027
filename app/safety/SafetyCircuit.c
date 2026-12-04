#include "SafetyCircuit.h"
#include "stm32g4xx_hal.h"

// USER CODE BEGIN Includes
// Get the error logging task handle
extern osThreadId_t SafetyTaskHandle;

//Set up global variable
ShutDownReason shutdownReason;

void TriggerShutdown(ShutDownReason reason) {
  
  //Trigger the shutdown Circuit.
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

  //Store the reason for the shutdown.
  shutdownReason = reason;

  //Wake logging task
  if (SafetyLoggingTaskHandle != NULL)
  {
      osThreadFlagsSet(SafetyLoggingTaskHandle, 0x01);
  }
}

void SafetyCircuit_Init(void) {
  //Set the shutdown pin to high to keep the circuit open.
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
}