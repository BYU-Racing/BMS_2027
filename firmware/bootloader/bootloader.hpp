// Filename:  bootloader.hpp
// Desc:      Header for bootloader
// Author:    Blake Hill

#pragma once
#include "boot_flash.h"
#include "bootldr_ctrl.hpp"
#include "CAN_message_t.h"
#include <cstdint>

constexpr uint32_t MAX_FIRMWARE_SIZE = 0x37000UL;
constexpr uint32_t MAX_FRAME_ID = (MAX_FIRMWARE_SIZE / EIGHT_BYTES) - 1;

constexpr uint32_t MAX_BOOTLOADER_SIZE = 0x8000;

constexpr uint32_t BOOTLOADER_START = BFLASH_BANK1_BASE;
constexpr uint32_t PROG1_START = BFLASH_BANK1_BASE + MAX_BOOTLOADER_SIZE;
constexpr uint32_t PROG2_START = BFLASH_BANK2_BASE;
constexpr uint32_t METADATA1_START = PROG1_START + MAX_FIRMWARE_SIZE;
constexpr uint32_t METADATA2_START = PROG2_START + MAX_FIRMWARE_SIZE;

constexpr uint32_t MAGIC = 0xBEEFCAFE;
constexpr uint32_t PADDING = 0xFFFFFFFF;

struct FirmwareSlot {
  BANK_NUM bank;
  uint32_t metadata_addr;
  uint32_t fw_addr_start;
  FirmwareMetadata metadata{};
};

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
    bool flash_unlocked_;
};

class Bootloader {
  public:
    // explicit Bootloader means you must explicitly create a Bootloader object; no copy-init or implicit conversion
    explicit Bootloader();

    // Write to the metadata segment
    bool write_metadata(uint32_t hw_id, uint32_t fw_ver_id, uint32_t len_bytes, const uint8_t hash[32]);
 
    // Write a data segment of new firmware image
    bool write_image_data(uint32_t frame_id, bflashUnit unit);

    // Erases the image currently loaded in to bank_
    bool erase_image();

    // Verifies that meta in memory @ addr matches its own crc
    bool verify_metadata(const uint32_t addr);

    // Verifies that the image's hash matches that of the metadata's
    bool verify_firmware(const uint32_t addr);

    // Runs the bootloader state machine
    void state_machine();

    // Parses CAN msg and handles it
    bool parse_can(const CAN_message_t& msg);

    // Jump to application code
    BootError jump_to_app();

    BootldrState get_state() const {
      return state_;
    }

    /* ======== Testing Funcs ======== */
    // Returns true if meta matches written metadata & crc is correct
    bool check_cur_metadata(const uint32_t addr, FirmwareMetadata meta);

  private:
    BootldrState state_;
    uint32_t meta_frames_received_; // Bitmask of received frames
    uint32_t frames_to_write_;
    uint32_t frames_written_;
    BootError error_;
    FirmwareSlot active_slot_{};
    FirmwareSlot update_slot_{};

    // Calculate crc of metadata
    uint32_t calculate_crc(const FirmwareMetadata* meta);
};
