#include "board.h"
#include "stm32g4xx_hal.h"

#define BOARD_LED_PIN GPIO_PIN_0

void board_toggle_led(void)
{
  HAL_GPIO_TogglePin(GPIOA, BOARD_LED_PIN);
}