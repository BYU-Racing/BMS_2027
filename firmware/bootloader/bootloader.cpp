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
Bootloader::Bootloader(BANK_NUM bank) : bank_(bank), state_(BootldrState::INIT) {
  metadata_addr_ = (bank == BANK_1) ? METADATA1_START : METADATA2_START;
  fw_addr_start_ = (bank == BANK_1) ? PROG1_START : PROG2_START;
  meta_frames_received_ = 0;
  frames_to_write_ = 0;
  frames_written_ = 0;
}

bool Bootloader::write_metadata(uint32_t hw_id, uint32_t fw_ver_id, uint32_t len_bytes, const uint8_t hash[32]) {
  FirmwareMetadata meta = {
    .magic = MAGIC,
    .hardware_id = hw_id,
    .firmware_version_id = fw_ver_id,
    .install_counter = active_metadata_.install_counter + 1,
    .length_bytes = len_bytes,
  };
  memcpy(meta.image_hash, hash, sizeof(meta.image_hash));
  meta.crc = calculate_crc(&meta);

  FlashGuard flash;
  if(!flash.unlocked()) {
    return false;
  }

  if(!bflash_erase_page(metadata_addr_, bank_)) {
    return false;
  }

  if(!bflash_write(metadata_addr_, &meta, sizeof(meta), bank_)) {
    return false;
  }
  new_metadata_ = meta;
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
  
  uint32_t addr = fw_addr_start_ + (frame_id * EIGHT_BYTES);
  return bflash_write_64bits(addr, data, bank_);
}

bool Bootloader::erase_image() {
  FlashGuard flash;
  if(!flash.unlocked()) {
    return false;
  }

  for(uint32_t i = 0; i < MAX_FIRMWARE_SIZE; i += BFLASH_PAGE_SIZE) {
    if(!bflash_erase_page(fw_addr_start_ + i, bank_)) {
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
  uint32_t len = new_metadata_.length_bytes;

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

  return (memcmp(new_metadata_.image_hash, hash, 32) == 0);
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