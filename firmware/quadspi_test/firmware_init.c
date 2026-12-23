#include "firmware.h"

void firmware_init(void) {
    MX_GPIO_Init();
    MX_QUADSPI1_Init();
    MX_IWDG_Init();
}