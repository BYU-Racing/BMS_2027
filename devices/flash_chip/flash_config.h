#ifndef FLASH_CONFIG_H
#define FLASH_CONFIG_H


#define EXT_FLASH_SECTOR_SIZE 4096U // "Uniform 4-Kbyte sectors"
#define EXT_FLASH_PAGE_SIZE 256U // "256-bytes per page in X1 or X4 mode"
#define EXT_FLASH_CAPACITY_BYTES (8U * 1024U * 1024U) //

//Erase time: Sector/Block: 25ms, Chip: 50ms (max)

#define FLASH_DATA_BLOCK_SIZE 28U
#define FLASH_DATA_CUR_ADDR_LOC 0U

#endif