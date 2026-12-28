// Filename:  bootldr_ctrl.hpp
// Desc:      Header for bootloader state machine and control code
// Author:    Blake Hill

#pragma once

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
