#include "stm32g4xx_hal.h"
#include "shutdown_circuit.h"

void StartShutdownCircuit(void)
{
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_SET);
}

void TriggerShutdownCircuit(void)
{
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
}
