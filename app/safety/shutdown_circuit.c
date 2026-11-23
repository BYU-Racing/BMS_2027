#include "stm32g4xx_hal.h"
#include "shutdown_circuit.h"

void TriggerShutdownCircuit(void)
{
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET);
}
