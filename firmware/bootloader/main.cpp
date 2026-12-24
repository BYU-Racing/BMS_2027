// Filename:  main.cpp
// Desc:      CAN Bootloader main.cpp
// Author:    Blake Hill

#include "boot_flash.h"
#include "bootloader.hpp"
#include "mbedtls/sha256.h"
#include "stm32g4xx_hal.h"
#include <cstring>

volatile bool hash_success;
volatile bool unlock_success;
volatile bool erase_success;
volatile bool write_success;
volatile bool verified_meta;
volatile bool verified_crc;
volatile bool verified_image;

int main() {
  HAL_Init();
  // Enable CRC peripheral clock
  __HAL_RCC_CRC_CLK_ENABLE();

  Bootloader bootloader(BANK_2);
  const char image[]   = "this land confuses your mind";
  uint32_t   image_len = strlen(image);
  uint8_t    hash[32];
  hash_success = mbedtls_sha256((const uint8_t*)image, image_len, hash, SHA_256) == 0;

  if (hash_success) {
    FlashGuard flash;
    unlock_success = flash.unlocked();
    if (unlock_success) {
      erase_success = bflash_erase_page(PROG2_START, BANK_2) && bflash_erase_page(METADATA2_START, BANK_2);
      if (erase_success) {
        write_success = bflash_write(PROG2_START, image, image_len, BANK_2);
      }
    }
  }

  if (write_success) {
    verified_meta = bootloader.write_metadata(2, 1, image_len, hash);
  }

  if (verified_meta) {
    verified_crc   = bootloader.verify_metadata(METADATA2_START);
    verified_image = bootloader.verify_firmware(PROG2_START);
  }

  while (1) {
    __NOP();
  }
}

extern "C" void SysTick_Handler(void) {
  HAL_IncTick();
}

extern "C" void Error_Handler(void) {
  while (1) {
  }
}