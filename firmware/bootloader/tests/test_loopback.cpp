// Filename:  test_loopback.cpp
// Desc:      CAN Bootloader loopback HW test
// Author:    Blake Hill

#ifndef BOOTLOADER_LOOPBACK
#error "Loopback test requires BOOTLOADER_LOOPBACK"
#endif

#include "CAN_message_t.h"
#include "boot_flash.h"
#include "bootldr_can_parse.hpp"
#include "bootloader.hpp"
#include "can_buses.h"
#include "mbedtls/sha256.h"
#include "stm32g4xx_hal.h"
#include "fdcan.h"
#include <cstdint>
#include <cstring>

volatile bool hash_success = false;
volatile bool verified_meta = false;
volatile bool verified_image = false;

int main() {
  HAL_Init();
  // Enable CRC peripheral clock
  __HAL_RCC_CRC_CLK_ENABLE();

  MX_FDCAN2_Init();

  can_bus_init(&DataCAN, &hfdcan2);

  if (!can_bus_start(&DataCAN))
    Error_Handler();

  Bootloader bootloader(BANK_2);
  const char image[]   = "this land confuses your mind";
  uint32_t   image_len = strlen(image);
  uint32_t   hw_id     = 0;
  uint32_t   fw_ver_id = 1;
  uint8_t    hash[32];
  hash_success = mbedtls_sha256((const uint8_t*)image, image_len, hash, SHA_256) == 0;

  if (!hash_success) {
    Error_Handler();
  }

  while (bootloader.get_state() < BootldrState::RECEIVING_META) {
    bootloader.state_machine();
  }

  for (uint32_t i = 0; i < 6; ++i) {
    CAN_message_t msg{};

    uint32_t frame_id = i;

    msg.id = (BootCAN::BYU_RACING_CAN_METADATA_FRAME_ID << BootCAN::ID_SHIFT) | (BootCAN::FRAME_MASK & frame_id);
    msg.flags.extended = true;
    msg.len            = 8;

    memset(msg.buf, 0xFF, sizeof(msg.buf));

    // Add in data
    switch (frame_id) {
      case BootCAN::META_FRAME_IDS: {
        memcpy(msg.buf, &hw_id, sizeof(hw_id));
        memcpy(msg.buf + 4, &fw_ver_id, sizeof(fw_ver_id));
        break;
      }
      case BootCAN::META_FRAME_LEN: {
        memcpy(msg.buf, &image_len, sizeof(image_len));
        break;
      }
      case BootCAN::META_FRAME_HASH1:
      case BootCAN::META_FRAME_HASH2:
      case BootCAN::META_FRAME_HASH3:
      case BootCAN::META_FRAME_HASH4: {
        memcpy(msg.buf, hash + (frame_id - BootCAN::META_FRAME_HASH1) * EIGHT_BYTES, EIGHT_BYTES);
      }
    }

    if (!can_bus_write(&DataCAN, &msg)) {
      Error_Handler();
    }
  }

  while (bootloader.get_state() < BootldrState::VERIFYING_META) {
    can_bus_service(&DataCAN);
    bootloader.state_machine();
  }

  while (bootloader.get_state() < BootldrState::RECEIVING_IMAGE) {
    bootloader.state_machine();
  }

  verified_meta = true;

  for (uint32_t i = 0; i < image_len; i += EIGHT_BYTES) {
    CAN_message_t msg{};

    uint32_t frame_id = i / 8;

    msg.id = (BootCAN::BYU_RACING_CAN_IMAGEDATA_FRAME_ID << BootCAN::ID_SHIFT) | (BootCAN::FRAME_MASK & frame_id);
    msg.flags.extended = true;
    msg.len            = 8;

    uint32_t remaining = image_len - i;
    uint32_t bytes     = remaining < 8 ? remaining : 8;

    memset(msg.buf, 0xFF, sizeof(msg.buf));
    memcpy(msg.buf, image + i, bytes);

    if (!can_bus_write(&DataCAN, &msg)) {
      Error_Handler();
    }
  }

  while (bootloader.get_state() < BootldrState::VERIFYING_IMAGE) {
    can_bus_service(&DataCAN);
    bootloader.state_machine();
  }

  while (bootloader.get_state() < BootldrState::APP_INIT) {
    bootloader.state_machine();
  }

  verified_image = true;

  while (1) {
    __NOP();
  }
}

extern "C" void FDCAN2_IT0_IRQHandler(void) {
  HAL_FDCAN_IRQHandler(&hfdcan2);
}

extern "C" void SysTick_Handler(void) {
  HAL_IncTick();
}

extern "C" void Error_Handler(void) {
  verified_image = false;
  while (1) {
  }
}