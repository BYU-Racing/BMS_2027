// Filename:  bootloader.hpp
// Desc:      Header for bootloader
// Author:    Blake Hill

#pragma once
#include "boot_flash.h"

constexpr uint32_t MAX_FIRMWARE_SIZE = 0x37000UL;

constexpr uint32_t MAX_BOOTLOADER_SIZE = 0x8000;

constexpr uint32_t BOOTLOADER_START = BFLASH_BANK1_BASE;
constexpr uint32_t PROG1_START = BFLASH_BANK1_BASE + MAX_BOOTLOADER_SIZE;
constexpr uint32_t PROG2_START = BFLASH_BANK2_BASE;
constexpr uint32_t METADATA1_START = PROG1_START + MAX_FIRMWARE_SIZE;
constexpr uint32_t METADATA2_START = PROG2_START + MAX_FIRMWARE_SIZE;

constexpr uint32_t MAGIC = 0xBEEFCAFE;
constexpr uint32_t PADDING = 0xFFFFFFFF;

typedef enum {
  SHA_256 = 0,
  SHA_224 = 1
} SHA_TYPE;

class FlashGuard {
  public:
    FlashGuard();
    ~FlashGuard();

    bool unlocked() const;

    // Disable copy constructor
    FlashGuard(const FlashGuard&) = delete;

    // Disable copy assignment operator
    FlashGuard& operator=(const FlashGuard&) = delete;
  
  private:
    bool flash_unlocked;
};

class Bootloader {
  public:
    explicit Bootloader(BANK_NUM bank);

    bool write_metadata(uint32_t hw_id, uint32_t fw_ver_id, uint32_t len_bytes, const uint8_t hash[32]);

    // Returns true if meta matches written metadata & crc is correct
    bool check_cur_metadata(const uint32_t addr, FirmwareMetadata meta);

    // Verifies that meta in memory @ addr matches its own crc
    bool verify_metadata(const uint32_t addr);

    // Verifies that the image's hash matches that of the metadata's
    bool verify_firmware(const uint32_t addr);

  private:
    BANK_NUM bank;
    uint32_t metadata_addr;
    uint32_t fw_addr_start;
    FirmwareMetadata metadata{};

    // Calculate crc of metadata
    uint32_t calculate_crc(const FirmwareMetadata* meta);
};

