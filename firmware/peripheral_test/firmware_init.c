#include "firmware.h"

void firmware_init(void)
{
  // initialize peripherals and create RTOS tasks.
  can_buses_init();
}