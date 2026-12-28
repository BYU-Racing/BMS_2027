// Filename:  boot_flash.h
// Desc:      Header for bootloader flash operations
// Author:    Blake Hill

#pragma once
#include <stdbool.h>
#include <stdint.h>

/* HAL Return type:
  typedef enum {
    HAL_OK       = 0x00U,
    HAL_ERROR    = 0x01U,
    HAL_BUSY     = 0x02U,
    HAL_TIMEOUT  = 0x03U
  } HAL_StatusTypeDef;
*/

#define BFLASH_BANK1_BASE 0x08000000UL
#define BFLASH_BANK2_BASE 0x08040000UL
#define BFLASH_BANK_SIZE 0x40000UL
#define BFLASH_PAGE_SIZE 2048UL
#define EIGHT_BYTES 8U

typedef struct {
    uint32_t magic;
    uint32_t hardware_id;
    uint32_t firmware_version_id;
    uint32_t install_counter;

    uint8_t image_hash[32];

    uint32_t length_bytes;
    uint32_t crc;
} FirmwareMetadata;

typedef union {
    uint8_t  bytes[8];
    uint16_t quarter[4];
    uint32_t half[2];
    uint64_t full;
} bflashUnit;

typedef enum {
  BANK_1 = 0,
  BANK_2 = 1
} BANK_NUM;

#ifdef __cplusplus
extern "C" {
#endif

// Erases page that addr is a part of
bool bflash_erase_page(uint32_t addr, BANK_NUM bank);

// Write a 64 bit segment to flash data @ addr
bool bflash_write_64bits(uint32_t addr, bflashUnit data, BANK_NUM bank);

// Writes arbitrary length and type data to addr
bool bflash_write(uint32_t addr, const void* data, uint32_t length, BANK_NUM bank);

// Reads in bflashUnit
bflashUnit bflash_read(uint32_t addr);

// Reads metadata at addr
FirmwareMetadata bflash_read_metadata(uint32_t addr);

#ifdef __cplusplus
}
#endif