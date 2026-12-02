#include "firmware.h"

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