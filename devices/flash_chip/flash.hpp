// Filename:  flash.hpp
// Desc:      Header for flash chip's memory interactions
// Author:    Blake Hill

#pragma once

// ======== Includes ========

#include <cstdint>
#include <optional>

#include "flash_config.h"

// ======== Defines ========

#define FLASH_DATA_SIZE_BYTES 32U
#define FLASH_ADDRENTRY_SIZE_BYTES 8U

// ======== Structs & Consts ========

// Struct for flash data we write to chip
struct FlashData {
    std::uint32_t timestamp;
    std::uint32_t volt_max;
    std::uint32_t volt_min;
    std::uint32_t temperature_max;
    std::uint32_t temperature_min;
    std::uint32_t current_max;
    std::uint32_t other;
    std::uint32_t padding;
}; // 32 bytes (pages are 256-byte aligned, this must be divisible by that)
static_assert(sizeof(FlashData) == FLASH_DATA_SIZE_BYTES);

// Struct for Flash address entry, stores last addr written to & checksum of addr
struct FlashAddrEntry {
    std::uint32_t lastWrittenAddr;
    std::uint32_t checksum;
};
static_assert(sizeof(FlashAddrEntry) == FLASH_ADDRENTRY_SIZE_BYTES);

/* MARK: Class Start */
class FlashStorage {
  public:
    FlashStorage();
    bool init();

    // Erases the sector that addr is a part of
    bool erase_sector(const std::uint32_t& sector_start);

    /* ===== Operations with current address; SAFE ===== */

    // Writes FlashData to the current flash addr, normal operations
    bool write_next_data(const FlashData& data);

    std::optional<FlashData>      read_cur_data();
    std::optional<FlashAddrEntry> read_cur_addr_entry();

    /* ======== Getters ======== */

    std::uint32_t get_session_first_addr() {
      return sessionFirstDataAddress;
    }
    std::uint32_t get_current_addr() {
      return curDataAddr;
    }

  private:
    // Recovers the last stored FlashAddrEntry on the chip; used at init()
    bool recover_entry_addr();

    // Attempts to read data from addr
    template <typename T> std::optional<T> read_from_addr(const std::uint32_t addr);

    // DANGEROUS: Writes data to any addr
    template <typename T> bool write_to_addr(const std::uint32_t addr, const T& data);

    // Writes in new AddrEntry and updates address variables
    bool update_cur_addr(const std::uint32_t new_addr);

    std::uint32_t next_entry_addr(const std::uint32_t& addr); // Gives next location of entry addr
    std::uint32_t next_data_addr(const std::uint32_t& addr);  // Gives next location of data addr

    // Variables for address entry locations
    std::uint32_t curEntryAddr  = EXT_FLASH_CAPACITY_BYTES;
    std::uint32_t nextEntryAddr = EXT_FLASH_CAPACITY_BYTES;

    // Variables for the current data address
    std::uint32_t curDataAddr             = EXT_FLASH_CAPACITY_BYTES;
    std::uint32_t nextDataAddr            = EXT_FLASH_CAPACITY_BYTES;
    std::uint32_t sessionFirstDataAddress = EXT_FLASH_CAPACITY_BYTES;
};