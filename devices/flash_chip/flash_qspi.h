#pragma once

#include <stdint.h>
#include "flash_config.h"

//File contains stubs for the driver for reading/writing to the flash memory chip.

//Possible success/error values pertaining to the flash chip.
typedef enum {
    FLASH_OK = 0,
    FLASH_ERROR,
    FLASH_BUSY,
    FLASH_TIMEOUT,
    FLASH_INVALID_ID,
    FLASH_NOT_INITIALIZED,
    FLASH_WRITE_PROTECTED,
    FLASH_INVALID_ADDRESS,
    FLASH_INVALID_ARGUMENT
} flash_status_t;

//Function stubs; TODO: find better datatypes than just void.

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initializes and configures the falsh chip.  This assumes that the QSPI peripheral will have already been initialized by the system.
 */
flash_status_t flash_init(void);

/**
 * Deinitializes the communication to the flash chip.  This function will most likely NOT be necessary (as I don't think there is an "off" button to the )
 */
flash_status_t flash_deinit(void);
flash_status_t flash_erase(uint32_t address, uint32_t size);
flash_status_t flash_write(uint32_t address, const void* data, uint32_t dataSizeBytes);
flash_status_t flash_read(uint32_t address, void* dst_data, uint32_t dataSizeBytes);

#ifdef __cplusplus
}
#endif

//Ownership: Jake Schulz, jakeyboom, (702) 686-8122.  Text me if you have any questions or find me on discord.
