#pragma once

#include <stdio.h>


//Will want to latch the reasons later

typedef enum {
  //I just got these from the rules EV.8.3.4
  //These are all the reasons that the BMS should trigger the shutdown circuit.

  //Voltage over permitted range
  OVERVOLTAGE = 0,
  
  //Voltage under permitted range
  UNDERVOLTAGE = 1,
  
  //Cells are too cold
  UNDERTEMPERATURE = 2,
  
  //Cells are too hot
  OVERTEMPERATURE = 3,
  
  //Overcurrent device has been tripped. IDK if we are gonna log those
  OVERCURRENTDEVICE = 4,
  
  //Missing or interrupted voltage or temperature measurements
  MISSINGDATA = 5,
  
  //Any Fault in the BMS
  BMSFAULT = 6
} ShutDownReason;

typedef struct {
  uint8_t reasons;
} ShutDownReasons;

#ifdef __cplusplus
extern "C" {
#endif

//Call whenever you need to trigger the shutdown circuit.
//This will also store the reason for the shutdown in a global variable
//And log it on the CAN line. 
void TriggerShutdown(ShutDownReasons reasons);

void SafetyCircuit_Init(void);

#ifdef __cplusplus
}
#endif