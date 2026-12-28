#include "safety_circuit.h"
#include "stm32g4xx_hal.h"
#include "cmsis_os2.h"
#include "app_bridge.h"
#include "can_bus.h"

// USER CODE BEGIN Includes
// Get the error logging task handle
extern osThreadId_t ErrorLoggingTaskHandle;

//Set up global variable
ShutDownReasons shutdownReasons;

void TriggerShutdown(ShutDownReasons reasons, int16_t errorModule, int16_t errorVoltageSensor, int16_t errorTempSensor) {
  
  //Trigger the shutdown Circuit.
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);

  // Activate logging
  //app_activateLogging();
  
  shutdownReasons = reasons;
  ErrorMessages errorMessages;
  errorMessages.reasons = reasons;
  errorMessages.errorModule = errorModule;
  errorMessages.errorVoltageSensor = errorVoltageSensor;
  errorMessages.errorTempSensor = errorTempSensor;

  LogErrors();
}

void SafetyCircuit_Init(void) {
  //Set the shutdown pin to high to keep the circuit open.
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
}

// Write errors to CAN bus
void LogErrors( errorMessages errorMessages) {
  // Call whatever Peter wants to do
  // Use James's function:
  // bool can_bus_send(CanBus *bus, uint32_t id, const uint8_t *data, size_t len);
  can_bus_send(&canBus, 0x123, (uint8_t*)&errorMessages, sizeof(errorMessages));
 /*
  Save the sensor and the module as ints
  Add them to the BMSinputs struct. 
  Pass them into the Trigger Shutdown function. 
 
 */

}