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

  enum Order { ORDER_LITTLE, ORDER_BIG };
  bool get_u16_le(const uint8_t *bytes, size_t len, uint16_t *result);
  bool get_u16_be(const uint8_t *bytes, size_t len, uint16_t *result);
  bool read_field(enum Order order, const uint8_t *data, size_t size, uint16_t *result);
  bool read_at(enum Order order, const uint8_t *data, size_t size, size_t offset, uint16_t *result);

#ifdef __cplusplus
}
#endif