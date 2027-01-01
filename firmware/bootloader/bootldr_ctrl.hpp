// Filename:  bootldr_ctrl.hpp
// Desc:      Header for bootloader state machine and control code
// Author:    Blake Hill

#pragma once

#include <cstdint>

#define FRAMES_FROM_BYTES(b) (((b) + 7U) / 8U)

enum class BootldrState {
  INIT,
  ERROR,
  VERIFY_ACTIVE,
  RECEIVING_META,
  VERIFYING_META,
  RECEIVING_IMAGE,
  VERIFYING_IMAGE,
  APP_INIT
};

enum class BootError {
  NONE,
  INVALID_LEN,
  INVALID_APP_VECT,
  CAN_ERR,
  BACKUP_REG_ERR
};

enum BootMode : uint32_t {
  TRY_START_APP = 0x0,
  UPDATE_IMAGE = 0x1
};

BootMode get_boot_mode();
