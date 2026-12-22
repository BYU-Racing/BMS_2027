// Filename: ltc6811_spi.c
// Desc: File for ltc6811 chip's spi interactions
#include "ltc6811.h"
#include "main.h"

#define CRC15_poly 0x4599
static uint16_t pec15Table[256];

void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; 
    DWT->CYCCNT = 0; //reset the count to zero
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

//PLEASE FOR THE LOVE OF GOD MAKE SURE TO ENABLE DWT OTHERWISE THIS IS A WHILE LOOP THAT WILL GO FOREVER (its off by default in the STM)
void delay_us(volatile uint32_t microseconds) //takes microseconds in
{
    uint32_t initial_ticks = DWT->CYCCNT; //start stopwatch at current clockcount
    uint32_t ticks = (HAL_RCC_GetHCLKFreq()/1000000); //convert frequency to microseconds
    microseconds *= ticks; //convert microseconds into ticks by mulitplying microseconds by number of ticks per microsecond
    while ((DWT->CYCCNT - initial_ticks) < microseconds);
}


void ltc_wakeup(SPI_HandleTypeDef *hspi, uint8_t n_chips, uint32_t us_wait)
{
    uint8_t nonsense = 0xFF;
    for (uint8_t i = 0; i < n_chips; i++) {
        HAL_GPIO_WritePin(LTC_CS_GPIO_Port, LTC_CS_Pin, GPIO_PIN_RESET);  // starts a new message
        HAL_SPI_Transmit(hspi, &nonsense, 1, 5);
        HAL_GPIO_WritePin(LTC_CS_GPIO_Port, LTC_CS_Pin, GPIO_PIN_SET);
        delay_us(us_wait);
    }
}



void init_PEC15_Table(void)
{
    uint16_t remainder;
    for (uint16_t i = 0; i < 256; i++)
    {
        remainder = i << 7; //move the number over 7 bits
        for (uint16_t bit = 8; bit > 0; --bit) 
        {
            if (remainder & 0x4000) // bit 14 0X00 0000 0000 0000 is 1
            {
                remainder  = ((remainder << 1));
                remainder = (remainder ^ CRC15_poly);
            }
            else // bit 14 is 0
            {
                remainder = ((remainder << 1));
            }
        }
        pec15Table[i] = remainder&0xFFFF; //add to pec table
    }
}

// pec15: calculates the 15-bit Packet Error Code for any number of bytes
// (datasheet page 76; the bit-by-bit version is Table 28 on page 54).
//   data = pointer to the first byte to protect (a 2-byte command, or one chip's 6 data bytes)
//   len  = how many bytes to run through
// Returns the PEC already shifted left 1, so it is ready to send: high byte (PEC0) first, then low byte (PEC1).
// init_PEC15_Table() must have run first, or every lookup returns 0 and every PEC comes out wrong.
// Check: the WRCFGA command {0x00, 0x01} must give 0x3D6E.
uint16_t pec15(const uint8_t *data, uint8_t len)
{
    uint16_t address;       // which of the 256 table entries to use for this byte
    uint16_t remainder = 16; // the seed: the datasheet starts every PEC at 0b000000000010000 (16)
    for (uint16_t i = 0; i < len; i++)
    {
        // Mix the next data byte into the top 8 bits of the 15-bit remainder.
        // remainder >> 7 lines up remainder bits 14..7 with the 8 data bits; & 0xff keeps the index in 0..255.
        address = ((remainder >> 7) ^ data[i]) & 0xff; //calculate PEC table address
        // Shift the remainder up a whole byte and fold in the precomputed result for those 8 bits.
        // This does the same work as 8 passes of the bit loop in init_PEC15_Table, all at once.
        remainder = (remainder << 8) ^ pec15Table[address];
    }
    // The PEC is 15 bits; the chip expects it in the top 15 bits of the 16-bit word with bit 0 = 0, so multiply by 2 (same as << 1).
    return (remainder*2);
}



