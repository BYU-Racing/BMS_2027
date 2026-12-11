// Filename: flash.cpp
// Desc: Flash chip memory interactions


#include "flash.hpp"
#include "flash_config.h"
#include "flash_qspi.h"

using std::uint32_t;
using std::pair;
using std::optional;

/* ===== HELPER FUNCTIONS ===== */

static uint32_t get_sector_start(const uint32_t &addr){
  return (addr / EXT_FLASH_SECTOR_SIZE) * EXT_FLASH_SECTOR_SIZE;
}

// MARK: FlashStorage
FlashStorage::FlashStorage() {
  auto entry_res = find_next_entry();
  if(!entry_res){
    throw "Flash Storage Init Error";
  }

  auto cur_addr_res = read_cur_addr();
  if(!cur_addr_res){
    throw "Flash Storage Init Error";
  }

  curEntryAddr = entry_res->first;
  nextEntryAddr = entry_res->second;

  sessionFirstAddress = *cur_addr_res;
  currentAddress = *cur_addr_res;
}

/* ===== ERASE ===== */

bool FlashStorage::erase_sector(const uint32_t &sector_start){
  return (flash_erase(sector_start, EXT_FLASH_SECTOR_SIZE) == flash_status_t::FLASH_OK);
}

/* ===== READ ===== */

optional<pair<uint32_t, uint32_t>> FlashStorage::find_next_entry(){
  std::unique_ptr<FlashAddrEntry> data = std::make_unique<FlashAddrEntry>(FLASH_DATA_CUR_ADDR_LOC);
  pair<uint32_t, uint32_t> entries = {FLASH_DATA_CUR_ADDR_LOC, sizeof(FlashAddrEntry)}; // curEntry, nextEntry
  for(;entries.second < EXT_FLASH_SECTOR_SIZE; entries.second += sizeof(FlashAddrEntry)){
    if(flash_read(curEntryAddr, data.get(), sizeof(*data)) == flash_status_t::FLASH_OK){
      entries.first = entries.second;
      continue;
    }
    return entries;
  }
  
  entries.first = entries.second;
  entries.second = FLASH_DATA_CUR_ADDR_LOC;
  return entries;
}

optional<uint32_t> FlashStorage::read_cur_addr(){
  std::unique_ptr<FlashAddrEntry> data = std::make_unique<FlashAddrEntry>(FLASH_DATA_CUR_ADDR_LOC);
  if(flash_read(curEntryAddr, data.get(), sizeof(*data)) != flash_status_t::FLASH_OK){
    return std::nullopt;
  }

  return data->nextAddr;
}

optional<FlashData> FlashStorage::read_cur_data(){
  std::unique_ptr<FlashData> data = std::make_unique<FlashData>(FLASH_DATA_CUR_ADDR_LOC);
  if(flash_read(FLASH_DATA_CUR_ADDR_LOC, data.get(), sizeof(*data)) != flash_status_t::FLASH_OK){
    return std::nullopt;
  }

  return *data;
}

optional<FlashData> read_from_addr(const std::uint32_t &cur_addr){
  std::unique_ptr<FlashData> data = std::make_unique<FlashData>();
  if(flash_read(cur_addr, data.get(), sizeof(*data)) != flash_status_t::FLASH_OK){
    return std::nullopt;
  }
  return *data;
}

optional<std::uint32_t> read_u32_from_addr(const std::uint32_t &cur_addr){
  std::unique_ptr<std::uint32_t> data = std::make_unique<std::uint32_t>();
  if(flash_read(cur_addr, data.get(), sizeof(*data)) != flash_status_t::FLASH_OK){
    return std::nullopt;
  }
  return *data;
}

/* ===== WRITE ===== */

bool FlashStorage::write_to_cur_addr(FlashData data){
  // Data size check; could be improved.
  if(sizeof(data) != sizeof(FlashData)){
    return false;
  }

  if(get_sector_start(currentAddress) == currentAddress){
    if(!erase_sector(currentAddress)){
      return false;
    }
  }
  
  if(flash_write(currentAddress, &data, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }

  if(!update_cur_addr(currentAddress + FLASH_DATA_BLOCK_SIZE)){
    return false;
  }

  return true;
}

bool FlashStorage::write_flashdata_to_addr(const uint32_t &addr, const FlashData &data){
  if(flash_write(addr, &data, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  return true;
}

bool FlashStorage::write_u32_to_addr(const std::uint32_t &addr, const std::uint32_t &data){
  if(flash_write(addr, &data, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  return true;
}

/* ===== UPDATE ADDR ===== */

bool FlashStorage::update_cur_addr(const uint32_t &new_addr){
  if(nextEntryAddr == FLASH_DATA_CUR_ADDR_LOC){
    if(!erase_sector(nextEntryAddr)) {
      return false;
    }
  }

  FlashAddrEntry newEntry;
  newEntry.nextAddr = new_addr;
  newEntry.checksum = new_addr;

  if(!write_addr_entry_to_addr(nextEntryAddr, newEntry)) {
    return false;
  }

  curEntryAddr = nextEntryAddr;
  nextEntryAddr += sizeof(FlashAddrEntry);
  if(nextEntryAddr >= EXT_FLASH_SECTOR_SIZE) {
    nextEntryAddr = FLASH_DATA_CUR_ADDR_LOC;
  }

  currentAddress = new_addr;
  return true;
}

bool FlashStorage::inc_addr(){
  uint32_t new_addr = currentAddress;
  if((currentAddress < sizeof(FlashAddrEntry)) || (EXT_FLASH_CAPACITY_BYTES - currentAddress >= sizeof(FlashAddrEntry))) {
    new_addr += sizeof(FlashAddrEntry);
  }
  return update_cur_addr(new_addr);
}

bool FlashStorage::write_addr_entry_to_addr(const std::uint32_t &addr, const FlashAddrEntry &entry){
  if(flash_write(addr, &entry, sizeof(entry)) != flash_status_t::FLASH_OK) {
    return false;
  }
  return true;
}

/* ===== GETTERS ===== */

std::uint32_t FlashStorage::get_session_first_addr(){
  return sessionFirstAddress;
}

std::uint32_t FlashStorage::get_current_addr(){
  return currentAddress;
}