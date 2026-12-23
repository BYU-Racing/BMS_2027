// Filename: ltc6811.h
// Desc: Header for ltc6811 device code
#include <stdint.h>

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

typedef struct
{
  uint8_t data[6];
} Ltc6811Data;

void ltc6811_send_cmd(uint16_t command);
void ltc6811_read_group(uint16_t command, Ltc6811Data data);
void ltc6811_write_group(uint16_t command, Ltc6811Data data);