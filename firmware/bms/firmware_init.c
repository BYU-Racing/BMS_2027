#include "can_buses.h"
#include "fdcan.h"
#include "firmware.h"
#include "can_buses.h"
#include "fdcan.h"
#include "gpio.h"
#include "iwdg.h"
#include "quadspi.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"
#include "iwdg.h"
#include "quadspi.h"
#include "spi.h"
#include "usart.h"

void firmware_init(void) {
  MX_GPIO_Init();
  MX_FDCAN2_Init();
  MX_QUADSPI1_Init();
  MX_SPI2_Init();
  MX_UART5_Init();
  MX_IWDG_Init();
  MX_FDCAN3_Init();

  can_buses_init();
}
