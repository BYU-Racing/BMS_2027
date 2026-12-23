// Filename:  flash.cpp
// Desc:      Flash chip memory interactions
// Author:    Blake Hill

// ======== Includes & Using ========

#include "flash.hpp"
#include "flash_qspi.h"

using std::optional;
using std::uint32_t;

// ======== Consts ========

static constexpr uint32_t ENTRY_START = 0;
static constexpr uint32_t ENTRY_END   = EXT_FLASH_SECTOR_SIZE;

static constexpr uint32_t DATA_START = ENTRY_END;
static constexpr uint32_t DATA_END   = EXT_FLASH_CAPACITY_BYTES;

static constexpr uint32_t EMPTY_DATA = 0xFFFFFFFF;

/* ======== HELPER FUNCTIONS ======== */

// Gets the start of the current 4kB sector
static uint32_t get_sector_start(const uint32_t& addr) {
  return (addr / EXT_FLASH_SECTOR_SIZE) * EXT_FLASH_SECTOR_SIZE;
}

/* ======== MARK: FlashStorage */

FlashStorage::FlashStorage() {
}

bool FlashStorage::init() {
  if (!recover_entry_addr()) {
    return false;
  }

  sessionFirstDataAddress = nextDataAddr;
  return true;
}

/* ======== ERASE ======== */

bool FlashStorage::erase_sector(const uint32_t& sector_start) {
  return (flash_erase(sector_start, EXT_FLASH_SECTOR_SIZE) == flash_status_t::FLASH_OK);
}

/* ======== MARK: RECOVER ADDR*/

bool FlashStorage::recover_entry_addr() {
  FlashAddrEntry last_data_addr{};
  uint32_t       curEntry  = ENTRY_START;
  uint32_t       nextEntry = ENTRY_START;

  for (; nextEntry < ENTRY_END; nextEntry += sizeof(FlashAddrEntry)) {
    auto res = read_from_addr<FlashAddrEntry>(nextEntry);
    if (!res) {
      return false;
    }

    // Found our first empty spot
    if (res->lastWrittenAddr == EMPTY_DATA) {
      break;
    }

    last_data_addr = *res;
    curEntry       = nextEntry;
  }

  if (nextEntry >= ENTRY_END) {
    nextEntry = ENTRY_START;
  }

  curEntryAddr  = curEntry;
  nextEntryAddr = nextEntry;

  // There are no entries at location 0
  if (curEntry == nextEntry) {
    curDataAddr  = DATA_START;
    nextDataAddr = DATA_START;
    return true;
  }

  if (last_data_addr.lastWrittenAddr != last_data_addr.checksum) {
    return false;
  }

  curDataAddr  = last_data_addr.lastWrittenAddr;
  nextDataAddr = next_data_addr(curDataAddr);
  return true;
}

/* ======== MARK: READ */

optional<FlashAddrEntry> FlashStorage::read_cur_addr_entry() {
  return read_from_addr<FlashAddrEntry>(curEntryAddr);
}

optional<FlashData> FlashStorage::read_cur_data() {
  return read_from_addr<FlashData>(curDataAddr);
}

template <typename T> std::optional<T> FlashStorage::read_from_addr(const std::uint32_t addr) {
  static_assert(std::is_trivially_copyable_v<T>);

  if (addr >= EXT_FLASH_CAPACITY_BYTES || sizeof(T) > (EXT_FLASH_CAPACITY_BYTES - addr)) {
    return std::nullopt;
  }

  T data{};

  if (flash_read(addr, &data, sizeof(T)) != flash_status_t::FLASH_OK) {
    return std::nullopt;
  }

  return data;
}


/* ======== MARK: WRITE */

bool FlashStorage::write_next_data(const FlashData& data) {
  if (get_sector_start(nextDataAddr) == nextDataAddr) {
    if (!erase_sector(nextDataAddr)) {
      return false;
    }
  }

  if (!write_to_addr(nextDataAddr, data)) {
    return false;
  }


  if (!update_cur_addr(nextDataAddr)) {
    return false;
  }

  return true;
}

template <typename T> bool FlashStorage::write_to_addr(const std::uint32_t addr, const T& data) {
  static_assert(std::is_trivially_copyable_v<T>);

  if (addr >= EXT_FLASH_CAPACITY_BYTES || sizeof(T) > (EXT_FLASH_CAPACITY_BYTES - addr)) {
    return false;
  }

  return flash_write(addr, &data, sizeof(T)) == flash_status_t::FLASH_OK;
}

/* ======== MARK: UPDATE ADDR */

bool FlashStorage::update_cur_addr(const uint32_t new_addr) {
  // Check if new_addr is within bounds
  if ((new_addr < DATA_START) || (new_addr >= DATA_END) || new_addr < (ENTRY_END - FLASH_DATA_SIZE_BYTES)) {
    return false;
  }

  // If next entry has looped, erase the entry sector
  if (nextEntryAddr == ENTRY_START) {
    if (!erase_sector(nextEntryAddr)) {
      return false;
    }
  }

  FlashAddrEntry newEntry;
  newEntry.lastWrittenAddr = new_addr;
  newEntry.checksum        = new_addr;

  // Write in new entry
  if (!write_to_addr(nextEntryAddr, newEntry)) {
    return false;
  }

  curEntryAddr  = nextEntryAddr;
  nextEntryAddr = next_entry_addr(nextEntryAddr);

  curDataAddr  = new_addr;
  nextDataAddr = next_data_addr(curDataAddr);
  return true;
}

/* ======== MARK: NEXT ADDR */

std::uint32_t FlashStorage::next_entry_addr(const uint32_t& addr) {
  uint32_t new_addr = addr + FLASH_ADDRENTRY_SIZE_BYTES;
  if (new_addr >= ENTRY_END || FLASH_ADDRENTRY_SIZE_BYTES > (ENTRY_END - new_addr)) {
    new_addr = ENTRY_START;
  }
  return new_addr;
}

std::uint32_t FlashStorage::next_data_addr(const uint32_t& addr) {
  uint32_t new_addr = addr + FLASH_DATA_SIZE_BYTES;
  if (new_addr >= DATA_END || FLASH_DATA_SIZE_BYTES > (DATA_END - new_addr)) {
    new_addr = DATA_START;
  }
  return new_addr;
}