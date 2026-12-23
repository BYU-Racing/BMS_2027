// Filename: ltc6811.c
// Desc: ltc6811 device code
// Authors: Josh Tai & Matthew Durbin

#include "ltc6811.h"

// Stores a function pointer, not a response buffer or a function result.
static ltc6811_transport_fn active_transport = NULL;

void ltc6811_set_transport(ltc6811_transport_fn transport)
{
  active_transport = transport;
}

static uint16_t pec15_calc(const uint8_t *data, size_t length)
{
  uint16_t remainder = 0x0010;
  // 15- bit Cyclic Redunanacy with 0x4599 as the generative polynomial

  for (size_t i = 0; i < length; i++)
  {
    remainder ^= (uint16_t)data[i] << 7;

    for (unsigned int bit = 0; bit < 8; bit++)
    {
      if ((remainder & 0x4000) != 0)
      {
        remainder = (uint16_t)((remainder << 1) ^ 0x4599);
      }
      else
      {
        remainder = (uint16_t)(remainder << 1);
      }

      remainder &= 0x7FFF;
    }
  }

  return (uint16_t)(remainder << 1);
}

static uint16_t decode_received_pec(uint8_t high_byte, uint8_t low_byte)
{ // 2nd recieved byte is the low byte
  uint16_t decoded_pec = ((uint16_t)high_byte << 8) | low_byte;
  return decoded_pec;
}

bool ltc6811_build_command(
  uint16_t command,
  uint8_t *packet,
  size_t packet_capacity)
{
  if (packet == NULL || packet_capacity < 4)
  {
    return false;
  };

  // constructing the the commands

  packet[0] = (uint8_t)(command >> 8);
  packet[1] = (uint8_t)command;

  // Calculate the PED and attach to the payload
  uint16_t pec = pec15_calc(packet, 2);

  packet[2] = (uint8_t)(pec >> 8);
  packet[3] = (uint8_t)pec;

  return true;
}

ltc6811_status_t ltc6811_transfer(
  const uint8_t *command_packet,
  size_t command_length,
  uint8_t *response,
  size_t response_capacity,
  size_t expected_response_length,
  size_t *received_length,
  uint32_t timeout_ms)
{
  if (received_length == NULL)
  {
    return LTC6811_INVALID_ARG;
  }

  *received_length = 0;

  if (command_length != 4 || timeout_ms <= 0)
  {
    return LTC6811_INVALID_ARG;
  }

  if (command_packet == NULL || response == NULL)
  {
    return LTC6811_INVALID_ARG;
  }

  if (expected_response_length > response_capacity || expected_response_length == 0)
  {
    return LTC6811_INVALID_ARG;
  }

  if (active_transport == NULL)
  {
    return LTC6811_NOT_CONFIGURED;
  }

  // Call the selected implementation with the caller's buffers and limits.
  return active_transport(
    command_packet,
    command_length,
    response,
    response_capacity,
    expected_response_length,
    received_length,
    timeout_ms);
}

ltc6811_status_t ltc6811_read_register_group(
  uint16_t command,
  uint8_t *data,
  size_t data_capacity,
  uint32_t timeout_ms)
{
  if (data == NULL || data_capacity < 6 || timeout_ms == 0)
  {
    return LTC6811_INVALID_ARG;
  }
  uint8_t command_buffer[4];
  uint8_t response_buffer[8];
  size_t received_length = 0;

  if (!ltc6811_build_command(command, command_buffer, sizeof(command_buffer)))
  {
    return LTC6811_INVALID_ARG;
  }

  ltc6811_status_t transfer_status = ltc6811_transfer(
    command_buffer,
    sizeof(command_buffer),
    response_buffer,
    sizeof(response_buffer),
    8,
    &received_length,
    timeout_ms);
  // conduct the transfer
  if (transfer_status != LTC6811_OK)
  {
    return transfer_status;
  }
  // Validate results
  if (received_length != 8)
  {
    return LTC6811_IO_ERROR;
  }
  // calcualter pec15
  uint16_t calculated_pec15 = pec15_calc(response_buffer, 6);
  uint16_t decoded_pec15 = decode_received_pec(response_buffer[6], response_buffer[7]);

  if (calculated_pec15 != decoded_pec15)
  {
    return LTC6811_PEC_ERROR;
  }

  //since validation succeded, we can copy from buffer into the code
  for (int i = 0; i < 6; i++)
  {
    data[i] = response_buffer[i];
  }
  return LTC6811_OK;
}

ltc6811_status_t ltc6811_read_register_chain(
  uint16_t command,
  size_t chip_count,
  uint8_t *data,
  size_t data_capacity,
  uint32_t timeout_ms)
{
  if (data == NULL || timeout_ms == 0 || chip_count == 0 || chip_count > 9)
  {
    return LTC6811_INVALID_ARG;
  }

  size_t expected_response_length = chip_count * 8;
  size_t required_data_length = chip_count * 6;

  if (data_capacity < required_data_length)
  {
    return LTC6811_INVALID_ARG;
  }

  uint8_t command_buffer[4];
  uint8_t response_buffer[72];
  size_t received_length = 0;

  if (!ltc6811_build_command(command, command_buffer, sizeof(command_buffer)))
  {
    return LTC6811_INVALID_ARG;
  }
  ltc6811_status_t transfer_status = ltc6811_transfer(
    command_buffer,
    sizeof(command_buffer),
    response_buffer,
    sizeof(response_buffer),
    expected_response_length,
    &received_length,
    timeout_ms);

  if (transfer_status != LTC6811_OK)
  {
    return transfer_status;
  }

  if (received_length != expected_response_length)
  {
    return LTC6811_IO_ERROR;
  }

  for (size_t i = 0; i < chip_count; i++)
  {
    size_t offset = i * 8;

    uint16_t calculated_pec = pec15_calc(
      &response_buffer[offset], 6);

    uint16_t received_pec = decode_received_pec(
      response_buffer[offset + 6],
      response_buffer[offset + 7]);

    if (calculated_pec != received_pec)
    {
      return LTC6811_PEC_ERROR;
    }
  }
  for (size_t i = 0; i < chip_count; i++)
  {
    size_t response_offset = i * 8;
    size_t data_offset = i * 6;

    for (size_t j = 0; j < 6; j++)
    {
      data[data_offset + j] = response_buffer[response_offset + j];
    }
  }

  return LTC6811_OK;
}