// Filename: ltc6811.h
// Desc: Header for ltc6811 device code

#ifndef LTC6811_H
#define LTC6811_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus 
extern "C"{
#endif

// Hexadecimal Commands
#define LTC6811_WRCFGA 0x0001u // Write configuration Register Group A
#define LTC6811_RDCFGA 0x0002u // Read configuration Group A

#define LTC6811_RDCVA 0x0004u // Read Cell Voltage Register Group A
#define LTC6811_RDCVB 0x0006u // Read Cell Voltage Register Group B
#define LTC6811_RDCVC 0x0008u // Read Cell Voltage Register Group C
#define LTC6811_RDCVD 0x000Au // Read Cell Voltage Register Group D

#define LTC6811_RDAUXA 0x000Cu // Read Auxiliary Register Group A
#define LTC6811_RDAUXB 0x000Eu // Read Auxiliary Register Group B

#define LTC6811_RDSTATA 0x0010u // Read Status Register Group A
#define LTC6811_RDSTATB 0x0012u // Read Status Register Group B

#define LTC6811_WRPWM 0x0020u // Write PWM Register Group
#define LTC6811_RDPWM 0x0022u // Read PWM Register Group

#define LTC6811_CLRCELL 0x0711u // Clear Cell Voltage Register Groups
#define LTC6811_CLRAUX 0x0712u  // Clear Auxiliary Register Groups
#define LTC6811_CLRSTAT 0x0713u // Clear Status Register Groups

#define LTC6811_PLADC 0x0714u // Poll ADC Conversion Status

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

#ifdef __cplusplus
}
#endif
#endif
