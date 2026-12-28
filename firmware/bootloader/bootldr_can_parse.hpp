// Filename:  bootldr_can_parse.hpp
// Desc:      Header for bootloader CAN parser
// Author:    Blake Hill

#pragma once
#include "CAN_message_t.h"
#include "bootloader.hpp"
#include <cstdint>

namespace BootCAN {
  constexpr uint32_t ID_SHIFT = 18;
  constexpr uint32_t FRAME_MASK = 0x7FFF;
  constexpr uint32_t META_FRAME_IDS = 0x0;
  constexpr uint32_t META_FRAME_LEN = 0x1;
  constexpr uint32_t META_FRAME_HASH1 = 0x2;
  constexpr uint32_t META_FRAME_HASH2 = 0x3;
  constexpr uint32_t META_FRAME_HASH3 = 0x4;
  constexpr uint32_t META_FRAME_HASH4 = 0x5;
  constexpr uint8_t  META_FULL_MASK = 0b111111;
  constexpr uint32_t BYU_RACING_CAN_METADATA_FRAME_ID = 0x5;
  constexpr uint32_t BYU_RACING_CAN_IMAGEDATA_FRAME_ID = 0x6;

  uint32_t get_msg_id(const CAN_message_t& msg);
  uint32_t get_frame_id(const CAN_message_t& msg);
}