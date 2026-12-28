#pragma once

#include <stdio.h>
#include <stdint.h>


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
  uint8_t reasons; // Bitmask of shutdown reasons
} ShutDownReasons;

typedef struct {
  ShutDownReasons reasons;
  int16_t errorModule;
  int16_t errorVoltageSensor;
  int16_t errorTempSensor;
} ErrorMessages;

#ifdef __cplusplus
extern "C" {
#endif


// Drive PA1 low, save the mask and notify the logging task.
void TriggerShutdown(ShutDownReasons reasons, int16_t errorModule, int16_t errorVoltageSensor, int16_t errorTempSensor);

void SafetyCircuit_Init(void);

// Write errors to CAN bus
void LogErrors();

#ifdef __cplusplus
}
#endif
