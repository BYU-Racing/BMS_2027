// Filename: utils.h
// Desc: Header for utils code
#include "utils.h"

bool get_u16_le(const uint8_t *bytes, size_t len, uint16_t *val)
{
  if (bytes == NULL || val == NULL || len < 2)
  {
    return false;
  }

  *val = (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
  return true;
}

bool get_u16_be(const uint8_t *bytes, size_t len, uint16_t *val)
{
  if (bytes == NULL || val == NULL || len < 2)
  {
    return false;
  }

  *val = (uint16_t)bytes[1] | ((uint16_t)bytes[0] << 8);
  return true;
}