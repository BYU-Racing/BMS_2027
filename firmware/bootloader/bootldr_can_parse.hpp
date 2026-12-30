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
  enum MetaFrame : uint32_t {
    IDS=0,
    LENGTH=1,
    HASH_START=2,
    HASH_END=(HASH_START + (sizeof(FirmwareMetadata::image_hash) / EIGHT_BYTES) - 1)
  };
  constexpr uint32_t META_FULL_MASK = (1U << (HASH_END + 1U)) - 1U;
  constexpr uint32_t BYU_RACING_CAN_METADATA_FRAME_ID = 0x5;
  constexpr uint32_t BYU_RACING_CAN_IMAGEDATA_FRAME_ID = 0x6;

  uint32_t get_msg_id(const CAN_message_t& msg);
  uint32_t get_frame_id(const CAN_message_t& msg);
}