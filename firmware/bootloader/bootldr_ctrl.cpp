// Filename:  bootldr_ctrl.cpp
// Desc:      Bootloader state machine and control code
// Author:    Blake Hill

#include "bootldr_ctrl.hpp"
#include "boot_flash.h"
#include "bootldr_can_parse.hpp"
#include "bootloader.hpp"
#include "can_buses.h"

/* ======= Control Helper Funcs ======= */

BootMode get_boot_mode() {
  if (TAMP->BKP0R == BootMode::UPDATE_IMAGE) {
    return BootMode::UPDATE_IMAGE;
  }

  return BootMode::TRY_START_APP;
}

/* ======= Bootloader Funcs ======= */

void Bootloader::state_machine() {
  switch (state_) {
    case BootldrState::INIT: {
      // verify/read two metadata segments, find the active one based on higher install counter, set the other to update
      // if neither are verified, error

      // BootMode mode = get_boot_mode();
      // if (mode == BootMode::UPDATE_IMAGE) {
      //   state_ = BootldrState::RECEIVING_META; // receive new image over CAN
      // } else {
      //   state_ = BootldrState::VERIFY_ACTIVE;
      // }

      new_metadata_.length_bytes = 0x9BD8;
      state_ = BootldrState::APP_INIT;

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
      error_ = jump_to_app();
      state_ = BootldrState::ERROR;
      break;
    }
    case BootldrState::ERROR: {
      // temp call, we will handle this case better later
      Error_Handler();
    }
  }
}

[[noreturn]] __attribute__((naked)) static void start_application(uint32_t msp, uint32_t reset_handler) {
  __asm volatile("msr msp, r0  \n"
                 "cpsie i      \n" // Restore interrupts
                 "bx r1        \n");
}

BootError Bootloader::jump_to_app() {
  if (new_metadata_.length_bytes < 8 || new_metadata_.length_bytes > MAX_FIRMWARE_SIZE) {
    return BootError::INVALID_LEN;
  }

  // Read app vectors
  const uint32_t* vectors   = reinterpret_cast<const uint32_t*>(fw_addr_start_);
  uint32_t        app_msp   = vectors[0];
  uint32_t        app_reset = vectors[1];

  // Validate app vectors
  if ((app_msp <= 0x20000000 || app_msp > 0x20020000) // msp is within stack 128 KiB
      || (app_msp & 0x7U)                             // needs 8-byte alignment -- if(app_msp % 8 != 0)
      || (!(app_reset & 0x1U)) // First bit indicates thumb instructions; Cortex-M4 only supports thumb instrs (32-bit
                               // or 16-bit shorthand).
  ) {
    return BootError::INVALID_APP_VECT;
  }

  // Set entry addr
  uint32_t entry = app_reset & ~0x1U;

  if (entry < fw_addr_start_ || entry >= fw_addr_start_ + new_metadata_.length_bytes) {
    return BootError::INVALID_APP_VECT;
  }

  // Stop CAN
  if (!can_bus_stop(&DataCAN)) {
    return BootError::CAN_ERR;
  }

  // Clear backup register from update request
  TAMP->BKP0R = BootMode::TRY_START_APP;
  if (TAMP->BKP0R != BootMode::TRY_START_APP) {
    return BootError::BACKUP_REG_ERR;
  }
  HAL_PWR_DisableBkUpAccess();

  // Disable interrupts
  __disable_irq();

  // Stop systick
  SysTick->CTRL = 0;
  SysTick->LOAD = 0;
  SysTick->VAL  = 0;

  // Disable and clear pending interrupts
  constexpr uint32_t irq_reg_groups = (FMAC_IRQn / 32U) + 1U;

  for (uint32_t i = 0; i < irq_reg_groups; ++i) {
    NVIC->ICER[i] = 0xFFFFFFFF;
    NVIC->ICPR[i] = 0xFFFFFFFF;
  }

  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk; // Clear interrupts for SysTick

  // Change VTOR
  SCB->VTOR = fw_addr_start_;

  // Barriers
  __DSB();
  __ISB();

  start_application(app_msp, app_reset);
}