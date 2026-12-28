// Filename:  main.c
// Desc:      test_bootloader.c
// Author:    Blake Hill

#include "bootloader.h"
#include "stm32g4xx_hal.h"
#include "boot_flash.h"
#include "mbedtls/sha256.h"
#include <string.h>

volatile bool hash_success;
volatile bool unlock_success;
volatile bool erase_success;
volatile bool write_success;
volatile bool lock_success;
volatile bool verified;
volatile bool verified_meta;
volatile bool verified_crc;
volatile bool verified_image;

volatile uint64_t read_data;
volatile FirmwareMetadata read_meta;
volatile uint32_t flash_error;

int main(void)
{
  HAL_Init();

  // Enable CRC peripheral clock
  __HAL_RCC_CRC_CLK_ENABLE();

  // Reset the CRC calc unit
  CRC->CR |= CRC_CR_RESET;

  uint32_t addr = BFLASH_BANK2_BASE;
  uint32_t addr_image = BFLASH_BANK2_BASE + 64;
  uint64_t data = 0xDEADBEEFBABECAFE;
  char image[] = "this land confuses your mind";
  uint32_t image_len = strlen(image);
  uint8_t hash[32];
  hash_success = mbedtls_sha256((const uint8_t*)image, image_len, hash, SHA_256) == 0;

  bflashUnit unit;
  unit.full = data;

  FirmwareMetadata meta = {
    .magic = 0x12345678,
    .hardware_id = 2,
    .firmware_version_id = 1,
    .length_bytes = image_len,
    .padding = UINT32_MAX
  };

  memcpy(meta.image_hash, hash, sizeof(hash));

  meta.crc = calculate_crc(&meta);

  unlock_success = bflash_init();

  read_meta = bflash_read_metadata(addr);

  if(unlock_success){
    erase_success = bflash_erase_page(addr);
    if(erase_success) write_success = bflash_write_64bits(addr, unit);
    read_data = bflash_read(addr).full;
    verified = write_success && (read_data == data);
  }

  if(verified) {
    erase_success = erase_success && bflash_erase_page(addr);
    if(erase_success) write_success = write_success && bflash_write(addr, &meta, sizeof(meta));
    read_meta = bflash_read_metadata(addr);
    verified_meta = memcmp((const void*)&meta, (const void*)&read_meta, sizeof(FirmwareMetadata)) == 0;
  }

  if(verified_meta) {
    write_success = write_success && bflash_write(addr_image, image, image_len);
    verified_crc = check_cur_metadata(addr, meta);
    verified_crc = verified_crc && verify_metadata(addr);
    verified_image = verify_firmware(addr_image, &meta);
  }

  lock_success = bflash_lock();

  while(1)
  {
    __NOP();
  }
}

void SysTick_Handler(void)
{
    HAL_IncTick();
}

void Error_Handler(void)
{
  while(1)
  {

  }
}