// Filename:  bootldr_can_parse.cpp
// Desc:      Bootloader CAN parser
// Author:    Blake Hill

#include "bootldr_can_parse.hpp"
#include "boot_flash.h"
#include "boot_utils.hpp"
#include "bootloader.hpp"
// #include "byu_racing_can.h"

namespace BootCAN {
  uint32_t get_msg_id(const CAN_message_t& msg) {
    return msg.id >> ID_SHIFT;
  }

  uint32_t get_frame_id(const CAN_message_t& msg) {
    return msg.id & FRAME_MASK;
  }
} // namespace BootCAN

bool Bootloader::parse_can(const CAN_message_t& msg) {
  if (!msg.flags.extended || msg.flags.remote || msg.len != 8 || msg.id & 0x38000U) {
    return false;
  }

  uint32_t frame_id = BootCAN::get_frame_id(msg);

  switch (BootCAN::get_msg_id(msg)) {
    case BootCAN::BYU_RACING_CAN_METADATA_FRAME_ID: {
      if (state_ != BootldrState::RECEIVING_META) {
        return false;
      }

      if (frame_id > BootCAN::META_FRAME_HASH4) {
        return false;
      }
      
      if (meta_frames_received_ & (1U << frame_id)) {
        return true;
      }

      switch (frame_id) {
        case BootCAN::META_FRAME_IDS: {
          new_metadata_.hardware_id         = bytes_to_u32(msg.buf);
          new_metadata_.firmware_version_id = bytes_to_u32(msg.buf + 4);
          break;
        }
        case BootCAN::META_FRAME_LEN: {
          new_metadata_.length_bytes = bytes_to_u32(msg.buf);
          break;
        }
        case BootCAN::META_FRAME_HASH1:
        case BootCAN::META_FRAME_HASH2:
        case BootCAN::META_FRAME_HASH3:
        case BootCAN::META_FRAME_HASH4: {
          uint32_t offset = (EIGHT_BYTES * (frame_id - BootCAN::META_FRAME_HASH1));
          memcpy(new_metadata_.image_hash + offset, msg.buf, EIGHT_BYTES);
          break;
        }
        default:
          return false;
      }

      meta_frames_received_ |= (1U << frame_id);
      return true;
    }

    case BootCAN::BYU_RACING_CAN_IMAGEDATA_FRAME_ID: {
      if (state_ != BootldrState::RECEIVING_IMAGE) {
        return false;
      }

      if(frame_id < frames_written_) {
        return true;
      }

      if(frame_id >= frames_to_write_ || frame_id != frames_written_) {
        return false;
      }

      bflashUnit unit;
      memcpy(unit.bytes, msg.buf, EIGHT_BYTES);
      
      if(!write_image_data(frame_id, unit)) {
        state_ = BootldrState::ERROR; // temp until we can do checks
        return false;
      }

      ++frames_written_;
      return true;
    }

    default:
      return false;
  }
}