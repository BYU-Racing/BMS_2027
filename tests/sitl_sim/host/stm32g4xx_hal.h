#pragma once
enum { GPIOA, GPIO_PIN_1 = 2, GPIO_PIN_RESET = 0, GPIO_PIN_SET = 1 };
#ifdef __cplusplus
extern "C"
#endif
void HAL_GPIO_WritePin(int port, int pin, int level);
