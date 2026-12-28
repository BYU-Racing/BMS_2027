// Filename:  bootldr_ctrl.cpp
// Desc:      Bootloader state machine and control code
// Author:    Blake Hill

#include "bootldr_ctrl.hpp"
#include "boot_flash.h"
#include "bootldr_can_parse.hpp"
#include "bootloader.hpp"
#include "can_buses.h"

void Bootloader::state_machine() {
  switch (state_) {
    case BootldrState::INIT: {
      state_ = BootldrState::RECEIVING_META; // temp
      break;
    }
    case BootldrState::VERIFY_ACTIVE: {
      // Verify active image, jump to app_init if so. Else, receive new meta & firmware
      break;
    }
    case BootldrState::RECEIVING_META: {
      CAN_message_t msg;
      if (can_bus_read(&DataCAN, &msg)) {
        parse_can(msg);
      }
      if (meta_frames_received_ == BootCAN::META_FULL_MASK) {
        FirmwareMetadata& m = new_metadata_;
        if (m.length_bytes == 0 || m.length_bytes > MAX_FIRMWARE_SIZE) { // Check HW id here too
          state_ = BootldrState::ERROR;
          return;
        }
        if (!write_metadata(m.hardware_id, m.firmware_version_id, m.length_bytes, m.image_hash)) {
          state_ = BootldrState::ERROR;
          return;
        }
        state_ = BootldrState::VERIFYING_META;
      }
      break;
    }
    case BootldrState::VERIFYING_META: {
      if (verify_metadata(metadata_addr_)) {
        if (!erase_image()) {
          state_ = BootldrState::ERROR;
          return;
        }
        frames_to_write_ = FRAMES_FROM_BYTES(new_metadata_.length_bytes);
        state_           = BootldrState::RECEIVING_IMAGE;
      } else {
        // meta_frames_received_ = 0;
        // state_                = BootldrState::RECEIVING_META;
        state_ = BootldrState::ERROR;
        return;
      }
      break;
    }
    case BootldrState::RECEIVING_IMAGE: {
      CAN_message_t msg;
      if (can_bus_read(&DataCAN, &msg)) {
        parse_can(msg);
      }
      if (frames_written_ == frames_to_write_) {
        state_ = BootldrState::VERIFYING_IMAGE;
      }
      break;
    }
    case BootldrState::VERIFYING_IMAGE: {
      if (verify_firmware(fw_addr_start_)) {
        state_ = BootldrState::APP_INIT;
      } else {
        meta_frames_received_ = 0;
        frames_written_       = 0;
        state_                = BootldrState::ERROR;
      }
      break;
    }
    case BootldrState::APP_INIT: {
      // Jump to the application
      break;
    }
    case BootldrState::ERROR: {
      // temp call, we will handle this case better later
      Error_Handler();
    }
  }
}