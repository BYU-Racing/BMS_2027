#include "firmware.h"
#include "gpio.h"
#include "fdcan.h"
#include "quadspi.h"
#include "spi.h"
#include "usart.h"
#include "can_buses.h"

void firmware_init(void)
{
  // initialize peripherals and create RTOS tasks.
  MX_GPIO_Init();
  MX_FDCAN2_Init();
  MX_QUADSPI1_Init();
  MX_SPI2_Init();
  MX_UART5_Init();
  MX_FDCAN3_Init();

  can_buses_init();
}