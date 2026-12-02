#include "SafetyCircuit.h"
#include "stm32g4xx_hal.h"



void TriggerShutdown(enum ShutDownReason reason) {
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_1, GPIO_PIN_RESET);
}