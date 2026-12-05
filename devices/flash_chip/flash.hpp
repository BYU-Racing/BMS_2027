// Filename: flash.hpp
// Desc: Header for flash chip's memory interactions

#pragma once

#include <cstdint>


struct FlashData {
  std::uint32_t timestamp;
  std::uint32_t volt_max;
  std::uint32_t volt_min;
  std::uint32_t temperature_max;
  std::uint32_t temperature_min;
  std::uint32_t current_max;
  std::uint32_t forgot;
}; // 28 bytes

class FlashStorage {
  public:
    FlashStorage();

    std::optional<std::uint32_t> read_cur_addr(); // Reads the current addr stored in flash chip at byte 0
    std::optional<FlashData> FlashStorage::read_cur_data(); // Read data at current addr

    bool write_to_cur_addr(FlashData data); // Writes FlashData to the current flash addr, normal ops
    bool update_cur_addr(const std::uint32_t &cur_addr); // Changes the cur_addr variable stored at Flash byte 0
    bool write_to_addr(const std::uint32_t &addr, const FlashData &data); // DANGEROUS: Writes FlashData to any addr
    bool write_u32_to_addr(const std::uint32_t &addr, const std::uint32_t &data); // DANGEROUS: Writes uint32 to any addr

    std::uint32_t get_session_first_addr();
    std::uint32_t get_current_addr();

  private:
    std::uint32_t sessionFirstAddress;
    std::uint32_t currentAddress;
};