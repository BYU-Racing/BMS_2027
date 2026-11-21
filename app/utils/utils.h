// Filename: utils.h
// Desc: Header for utils code
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

  bool get_u16_le(const uint8_t *bytes, size_t len, uint16_t *val);
  bool get_u16_be(const uint8_t *bytes, size_t len, uint16_t *val);

#ifdef __cplusplus
}
#endif