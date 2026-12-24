// Filename:  bootloader.cpp
// Desc:      Bootloader file
// Author:    Blake Hill

#include "bootloader.hpp"
#include "mbedtls/sha256.h"
#include "stm32g4xx_hal.h"
#include <stddef.h>
#include <string.h>

// MARK: FlashGuard
FlashGuard::FlashGuard() : flash_unlocked(HAL_FLASH_Unlock() == HAL_OK) {}

FlashGuard::~FlashGuard(){
  if(flash_unlocked) {
    HAL_FLASH_Lock();
  }
}

bool FlashGuard::unlocked() const {
  return flash_unlocked;
}

// MARK: Bootloader
Bootloader::Bootloader(BANK_NUM bank) : bank(bank) {
  metadata_addr = (bank == BANK_1) ? METADATA1_START : METADATA2_START;
  fw_addr_start = (bank == BANK_1) ? PROG1_START : PROG2_START;
}

bool Bootloader::write_metadata(uint32_t hw_id, uint32_t fw_ver_id, uint32_t len_bytes, const uint8_t hash[32]) {
  FirmwareMetadata meta = {
    .magic = MAGIC,
    .hardware_id = hw_id,
    .firmware_version_id = fw_ver_id,
    .length_bytes = len_bytes,
    .padding = PADDING
  };
  memcpy(meta.image_hash, hash, sizeof(meta.image_hash));
  meta.crc = calculate_crc(&meta);

  FlashGuard flash;
  if(!flash.unlocked()) {
    return false;
  }

  if(!bflash_write(metadata_addr, &meta, sizeof(meta), bank)) {
    return false;
  }
  metadata = meta;
  return true;
}

bool Bootloader::check_cur_metadata(const uint32_t addr, FirmwareMetadata meta) {
  if (!verify_metadata(addr)) {
    return false;
  }

  FirmwareMetadata read_meta = bflash_read_metadata(addr);
  return memcmp((const void*)&meta, (const void*)&read_meta, sizeof(FirmwareMetadata)) == 0;
}

bool Bootloader::verify_metadata(const uint32_t addr) {
  FirmwareMetadata read_meta = bflash_read_metadata(addr);
  return calculate_crc(&read_meta) == read_meta.crc;
}

bool Bootloader::verify_firmware(const uint32_t addr) {
  uint32_t len = metadata.length_bytes;

  if (len == 0 || len > MAX_FIRMWARE_SIZE) {
    return false;
  }
  if (addr < BFLASH_BANK2_BASE || addr > BFLASH_BANK2_BASE + BFLASH_BANK_SIZE - len) {
    return false;
  }

  uint8_t hash[32];

  if (mbedtls_sha256((const uint8_t*)addr, len, hash, SHA_256) != 0) {
    return false;
  }

  return (memcmp(metadata.image_hash, hash, 32) == 0);
}

/* ======== Private Funcs ======== */

uint32_t Bootloader::calculate_crc(const FirmwareMetadata* meta) {
  CRC->CR |= CRC_CR_RESET;
  const uint8_t* data = (const uint8_t*)meta;

  for (uint32_t i = 0; i < offsetof(FirmwareMetadata, crc); i += 4) {
    uint32_t word;
    memcpy(&word, data + i, sizeof(word));

    CRC->DR = word;
  }

  return CRC->DR;
}