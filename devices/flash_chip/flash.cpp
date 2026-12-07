// Filename: flash.cpp
// Desc: Flash chip memory interactions
#include <memory>
#include <optional>

#include "flash.hpp"
#include "flash_config.h"
#include "flash_qspi.h"

using std::uint32_t;

static uint32_t get_sector_start(const uint32_t &addr){
  return (addr / EXT_FLASH_SECTOR_SIZE) * EXT_FLASH_SECTOR_SIZE;
}


FlashStorage::FlashStorage() {
  auto cur_addr_res = read_cur_addr();
  if(!cur_addr_res){
    throw "Flash Storage Init Error";
  }

  sessionFirstAddress = *cur_addr_res;
  currentAddress = *cur_addr_res;
}


std::optional<std::uint32_t> FlashStorage::read_cur_addr(){
  std::unique_ptr<uint32_t> data = std::make_unique<uint32_t>(FLASH_DATA_CUR_ADDR_LOC);
  if(flash_read(FLASH_DATA_CUR_ADDR_LOC, data.get(), sizeof(*data)) != flash_status_t::FLASH_OK){
    return std::nullopt;
  }

  return *data;
}

std::optional<FlashData> FlashStorage::read_cur_data(){
  std::unique_ptr<FlashData> data = std::make_unique<FlashData>(FLASH_DATA_CUR_ADDR_LOC);
  if(flash_read(FLASH_DATA_CUR_ADDR_LOC, data.get(), sizeof(*data)) != flash_status_t::FLASH_OK){
    return std::nullopt;
  }

  return *data;
}

bool FlashStorage::write_to_cur_addr(FlashData data){
  // Data size check; could be improved.
  if(sizeof(data) > sizeof(FlashData)){
    return false;
  }

  if(flash_erase(currentAddress, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  if(flash_write(currentAddress, &data, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }

  if(!update_cur_addr(currentAddress + FLASH_DATA_BLOCK_SIZE)){
    return false;
  }

  return true;
}

bool FlashStorage::update_cur_addr(const uint32_t &new_addr){
  if(flash_erase(FLASH_DATA_CUR_ADDR_LOC, sizeof(new_addr)) != flash_status_t::FLASH_OK) {
    return false;
  }
  if(flash_write(FLASH_DATA_CUR_ADDR_LOC, &new_addr, sizeof(new_addr)) != flash_status_t::FLASH_OK) {
    return false;
  }

  currentAddress = new_addr;
  return true;
}

bool FlashStorage::write_to_addr(const uint32_t &addr, const FlashData &data){
  if(flash_erase(addr, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  if(flash_write(addr, &data, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  return true;
}

bool FlashStorage::write_u32_to_addr(const std::uint32_t &addr, const std::uint32_t &data){
  if(flash_erase(addr, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  if(flash_write(addr, &data, sizeof(data)) != flash_status_t::FLASH_OK) {
    return false;
  }
  return true;
}

std::uint32_t FlashStorage::get_session_first_addr(){
  return sessionFirstAddress;
}

std::uint32_t FlashStorage::get_current_addr(){
  return currentAddress;
}