// Filename:  bootloader.cpp
// Desc:      Bootloader file
// Author:    Blake Hill

#include "bootloader.hpp"
#include "mbedtls/sha256.h"
#include "stm32g4xx_hal.h"
#include <cstdint>
#include <stddef.h>
#include <string.h>

// MARK: FlashGuard
FlashGuard::FlashGuard() : flash_unlocked_(HAL_FLASH_Unlock() == HAL_OK) {}

FlashGuard::~FlashGuard(){
  if(flash_unlocked_) {
    HAL_FLASH_Lock();
  }
}

bool FlashGuard::unlocked() const {
  return flash_unlocked_;
}

// MARK: Bootloader
Bootloader::Bootloader() : state_(BootldrState::INIT) {
  update_slot_.bank = BANK_2;
  update_slot_.metadata_addr = METADATA2_START;
  update_slot_.fw_addr_start = PROG2_START;

  meta_frames_received_ = 0;
  frames_to_write_ = 0;
  frames_written_ = 0;
  error_ = BootError::NONE;
}

bool Bootloader::write_metadata(uint32_t hw_id, uint32_t fw_ver_id, uint32_t len_bytes, const uint8_t hash[32]) {
  FirmwareMetadata meta = {
    .magic = MAGIC,
    .hardware_id = hw_id,
    .firmware_version_id = fw_ver_id,
    .install_counter = active_slot_.metadata.install_counter + 1,
    .length_bytes = len_bytes,
  };
  memcpy(meta.image_hash, hash, sizeof(meta.image_hash));
  meta.crc = calculate_crc(&meta);

  FlashGuard flash;
  if(!flash.unlocked()) {
    return false;
  }

  if(!bflash_erase_page(update_slot_.metadata_addr, update_slot_.bank)) {
    return false;
  }

  if(!bflash_write(update_slot_.metadata_addr, &meta, sizeof(meta), update_slot_.bank)) {
    return false;
  }
  update_slot_.metadata = meta;
  return true;
}

bool Bootloader::write_image_data(uint32_t frame_id, bflashUnit data) {
  if(frame_id > MAX_FRAME_ID) {
    return false;
  }

  FlashGuard flash;
  if(!flash.unlocked()) {
    return false;
  }
  
  uint32_t addr = update_slot_.fw_addr_start + (frame_id * EIGHT_BYTES);
  return bflash_write_64bits(addr, data, update_slot_.bank);
}

bool Bootloader::erase_image() {
  FlashGuard flash;
  if(!flash.unlocked()) {
    return false;
  }

  for(uint32_t i = 0; i < MAX_FIRMWARE_SIZE; i += BFLASH_PAGE_SIZE) {
    if(!bflash_erase_page(update_slot_.fw_addr_start + i, update_slot_.bank)) {
      return false;
    }
  }

  return true;
}

bool Bootloader::verify_metadata(const uint32_t addr) {
  FirmwareMetadata read_meta = bflash_read_metadata(addr);
  return calculate_crc(&read_meta) == read_meta.crc;
}

bool Bootloader::verify_firmware(const uint32_t addr) {
  uint32_t len = update_slot_.metadata.length_bytes;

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

  return (memcmp(update_slot_.metadata.image_hash, hash, 32) == 0);
}

/* ======== Testing Funcs ======== */

bool Bootloader::check_cur_metadata(const uint32_t addr, FirmwareMetadata meta) {
  if (!verify_metadata(addr)) {
    return false;
  }

  FirmwareMetadata read_meta = bflash_read_metadata(addr);
  return memcmp((const void*)&meta, (const void*)&read_meta, sizeof(FirmwareMetadata)) == 0;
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