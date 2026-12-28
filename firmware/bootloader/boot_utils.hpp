// Filename:  boot_utils.hpp
// Desc:      C++ utility functions
// Author:    Blake Hill

#pragma once

#include <cstdint>
#include <cstring>

inline uint32_t bytes_to_u32(const uint8_t bytes[4]) {
  uint32_t val;
  memcpy(&val, bytes, sizeof(val));
  return val;
}