#ifndef LTC6811_H
#define LTC6811_H
#include <stdbool.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

// Interface specification
typedef enum
{
  LTC6811_OK,
  LTC6811_INVALID_ARG,
  LTC6811_NOT_CONFIGURED,
  LTC6811_IO_ERROR,
  LTC6811_TIMEOUT,
  LTC6811_PEC_ERROR
} ltc6811_status_t;

// Type of function that performs a complete command/read transaction.
// Implementations must respect buffer capacity and the total timeout,
// report bytes actually received, and return OK only for a complete reply.
// This layer moves bytes; it does not validate LTC response PEC.
typedef ltc6811_status_t (*ltc6811_transport_fn)(
  const uint8_t *command_packet,
  size_t command_length,
  uint8_t *response,
  size_t response_capacity,
  size_t expected_response_length,
  size_t *received_length,
  uint32_t timeout_ms);

// Select once during setup, before tasks use the driver.
// Passing NULL disconnects the transport. Do not change it during a transfer.
void ltc6811_set_transport(ltc6811_transport_fn transport);

ltc6811_status_t ltc6811_transfer(
  const uint8_t *command_packet,
  size_t command_length,
  uint8_t *response,
  size_t response_capacity,
  size_t expected_response_length,
  size_t *received_length,
  uint32_t timeout_ms);

bool ltc6811_build_command(uint16_t command, uint8_t *packet, size_t packet_capacity);

ltc6811_status_t ltc6811_read_register_group(
  uint16_t command,
  uint8_t *data,
  size_t data_capacity,
  uint32_t timeout_ms);

ltc6811_status_t ltc6811_read_register_chain(
  uint16_t command,
  size_t chip_count,
  uint8_t *data,
  size_t data_capacity,
  uint32_t timeout_ms);

#endif
