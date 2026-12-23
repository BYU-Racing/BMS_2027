#include "safety_circuit.h"
#include "stm32g4xx_hal.h"
#include "cmsis_os2.h"
#include "app_bridge.h"


// USER CODE BEGIN Includes
// Get the error logging task handle
extern osThreadId_t ErrorLoggingTaskHandle;

//Set up global variable
ShutDownReasons shutdownReasons;

void TriggerShutdown(ShutDownReasons reasons) {
  
  //Trigger the shutdown Circuit.
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

  // Activate logging
  app_activateLogging();
  
  shutdownReasons = reasons;

  //Wake logging task
  // if (ErrorLoggingTaskHandle  != NULL)
  // {
  //     osThreadFlagsSet(ErrorLoggingTaskHandle, 0x01);
  // }
}

void SafetyCircuit_Init(void) {
  //Set the shutdown pin to high to keep the circuit open.
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
}

// Write errors to CAN bus
void LogErrors(){
  // Call whatever Peter wants to do
  // Use James's function:
  // bool can_bus_send(CanBus *bus, uint32_t id, const uint8_t *data, size_t len);
}