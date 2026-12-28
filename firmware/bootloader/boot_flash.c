// Filename:  boot_flash.h
// Desc:      Bootloader flash operations
// Author:    Blake Hill

#include "boot_flash.h"
#include "stm32g4xx_hal.h"
#include <string.h>


/* Helper Funcs */

static uint32_t getPageFromAddr(uint32_t bankBase, uint32_t addr) {
  return (addr - bankBase) / BFLASH_PAGE_SIZE;
}

bool bflash_erase_page(uint32_t addr, BANK_NUM bank) {
  uint32_t bank_num;
  uint32_t bank_base;
  if (bank == BANK_1) {
    bank_num  = FLASH_BANK_1;
    bank_base = BFLASH_BANK1_BASE;
  } else {
    bank_num  = FLASH_BANK_2;
    bank_base = BFLASH_BANK2_BASE;
  }

  if (addr < bank_base || addr > bank_base + BFLASH_BANK_SIZE - EIGHT_BYTES) {
    return false;
  }

  uint32_t page_error = 0;

  FLASH_EraseInitTypeDef erase_config = {
    .TypeErase = FLASH_TYPEERASE_PAGES, .Banks = bank_num, .Page = getPageFromAddr(bank_base, addr), .NbPages = 1};

  return HAL_FLASHEx_Erase(&erase_config, &page_error) == HAL_OK;
}

bool bflash_write_64bits(uint32_t addr, bflashUnit unit, BANK_NUM bank) {
  if (addr % EIGHT_BYTES != 0) return false;

  uint32_t bank_base = (bank == BANK_1) ? BFLASH_BANK1_BASE : BFLASH_BANK2_BASE;

  if (addr < bank_base || addr > bank_base + BFLASH_BANK_SIZE - EIGHT_BYTES) {
    return false;
  }

  return (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr, unit.full) == HAL_OK);
}

bool bflash_write(uint32_t addr, const void* data, uint32_t length, BANK_NUM bank) {
  const uint8_t* src       = data;
  uint32_t       remaining = length;

  for (uint32_t i = 0; i < length; i += EIGHT_BYTES, remaining -= EIGHT_BYTES) {
    uint32_t num_bytes = remaining < EIGHT_BYTES ? remaining : EIGHT_BYTES;

    bflashUnit unit;
    unit.full = UINT64_MAX;

    memcpy(unit.bytes, src + i, num_bytes);

    if (!bflash_write_64bits(addr + i, unit, bank)) {
      return false;
    }
  }
  return true;
}

bflashUnit bflash_read(uint32_t addr) {
  bflashUnit unit;

  unit.full = *(volatile const uint64_t*)addr;

  return unit;
}

FirmwareMetadata bflash_read_metadata(uint32_t addr) {
  FirmwareMetadata mData = *(volatile const FirmwareMetadata*)addr;
  return mData;
}