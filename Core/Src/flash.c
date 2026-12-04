
#ifndef FLASH_C
#define FLASH_C

#include "../Inc/flash.h"
#include "../Inc/flash_config.h"
#include "quadspi.h"
#include <stdint.h>
#include <stdbool.h>
// File contains stubs for the driver for reading/writing to the flash memory chip.

static bool initialized;

/**
 * Initializes and configures the falsh chip.  This assumes that the QSPI peripheral will have already been initialized by the system.
 */
flash_status_t flash_init(void)
{
    //Determine if QSPI has properly been configured.
    if (HAL_QSPI_GetState(&hqspi1) != HAL_QSPI_STATE_READY)
    {
        return FLASH_ERROR;
    }

    //Step 2: create the command to help enable the x4 data lines mode on the chip.
    QSPI_CommandTypeDef cmd = {
        .Instruction = 0x38U, //instruction for enabling QSPI mode
        .Address = 0U,
        .AlternateBytes = 0U,
        .AddressSize = QSPI_ADDRESS_24_BITS,
        .AlternateBytesSize = QSPI_ALTERNATE_BYTES_8_BITS,
        .DummyCycles = 0U,
        .InstructionMode = QSPI_INSTRUCTION_1_LINE,
        .AddressMode = QSPI_ADDRESS_NONE,
        .DataMode = QSPI_DATA_NONE,
        .NbData = 0U,
        .DdrMode = QSPI_DDR_MODE_DISABLE,
        .DdrHoldHalfCycle = QSPI_DDR_HHC_ANALOG_DELAY,
        .SIOOMode = QSPI_SIOO_INST_EVERY_CMD
    };


}

/**
 * Deinitializes the communication to the flash chip.  This function will most likely NOT be necessary (as I don't think there is an "off" button to the )
 */
flash_status_t flash_deinit(void)
{
}

/**
 * Erases sectors containing data.  Note that an address must begin at the start of a sector; if not, overwriting the data with 1s will fail.
 */
flash_status_t flash_erase(uint32_t sectorStartAddress, uint32_t size)
{
    // The first thing that we will do is confirm that the given address is sector aligned.
    if (sectorStartAddress % EXT_FLASH_SECTOR_SIZE != 0U)
    {
        // Sector was not aligned and so we need to return an error.
        return FLASH_INVALID_ADDRESS;
    } else if()

    // Step 2: Configure the flash chip for either writing or erasing (depending on how that goes)
}

flash_status_t flash_write(uint32_t address, const void *data, uint32_t dataSizeBytes)
{
    // Checks if the flash and QSPI were intiialized.
    if (!initialized)
    {
        return FLASH_NOT_INITIALIZED;
    }
    else if (HAL_QSPI_GetState(&hqspi1) != HAL_QSPI_STATE_READY)
    {
        return FLASH_ERROR;
    }
    // TODO: ipmlement check for if writing is going to try to go out of bounds.

    // Now, we will need to initialize a write by enabling certain registers in order to write to the chip.
    // TODO: ENABLE REGISTERS FOR WRITING

    // Now, with the registers enabled, I will configure the QSPI for writing.
}

flash_status_t flash_read(uint32_t address, void *data, uint32_t dataSizeBytes)
{
}

// Ownership: Jake Schulz, jakeyboom, (702) 686-8122.  Text me if you have any questions or find me on discord.

#endif // FLASH_C