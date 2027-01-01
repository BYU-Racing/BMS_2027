// Filename:  main.cpp
// Desc:      CAN Bootloader main.cpp
// Author:    Blake Hill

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

void init_can();
void init_backup_regs();

int main() {
  HAL_Init();
  // Enable CRC peripheral clock
  __HAL_RCC_CRC_CLK_ENABLE();

  init_can();
  init_backup_regs();

  // Look in flash to find active bank and inactive bank
  // Check option bytes for state to start bootloader in
  // Create bootloader object
  Bootloader bootloader(BANK_2);

  // Run a loop of servicing the can bus and ticking the state machine

  while (1) {
    can_bus_service(&DataCAN);
    bootloader.state_machine();
  }
}

void init_can() {
  MX_FDCAN2_Init();

  can_bus_init(&DataCAN, &hfdcan2);

  if (!can_bus_start(&DataCAN))
    Error_Handler();
}

void init_backup_regs() {
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_RCC_RTCAPB_CLK_ENABLE();

  HAL_PWR_EnableBkUpAccess();

  while(!(PWR->CR1 & PWR_CR1_DBP)) {}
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