// Filename: utils.h
// Desc: Header for utils code
#include "utils.h"

bool get_u16_le(const uint8_t *bytes, size_t len, uint16_t *result)
{
  if (bytes == NULL || result == NULL || len < 2)
  {
    return false;
  }

  *result = (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
  return true;
}

bool get_u16_be(const uint8_t *bytes, size_t len, uint16_t *result)
{
  if (bytes == NULL || result == NULL || len < 2)
  {
    return false;
  }

  *result = (uint16_t)bytes[1] | ((uint16_t)bytes[0] << 8);
  return true;
}

bool read_field(enum Order order, const uint8_t *data, size_t size, uint16_t *result) {
    if (size < 2 || data == NULL || result == NULL) {
        return false;
    }
    switch (order) {
    case ORDER_LITTLE:
        if(get_u16_le(data, size, result)) return true;
        break;
    case ORDER_BIG:
        if(get_u16_be(data, size, result)) return true;
        break;
    default:
        return false;
    }
    return false;
}

bool read_at(
    enum Order order, const uint8_t *data, size_t size, size_t offset,
    uint16_t *result
) {
    if (size < 2 || data == NULL || result == NULL || offset > (size - 2)) {
        return false;
    }
    return read_field(order, data + offset, size, result);
}