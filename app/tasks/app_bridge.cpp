#include "app_bridge.h"
#include "can_bus.h"
#include "can_buses.h"
#include "can_parser.hpp"
#include "control.hpp"
#include "validation.hpp"
#include <utility>
#include "ltc6811.h"
#include "cmsis_os2.h"
#include "main.h"

#if defined(FW_BMS)
// extra includes
#endif

ControlLogic control;
BmsInputs    inputs{};
BmsOutputs   outputs{};
PackReadings packData{};
static osMutexId_t pack_mutex = nullptr;

// CAN data structs
MotorCanData motorData{};
DataCanData  canData{};

// Error logging/shutdown circuit
bool errorLoggingActive = false;

extern "C" void app_init() {
  control = ControlLogic();

      // Mark readings missings since none are acquire at init
    for (size_t module = 0; module < NUM_MODULES; module++)
    {
        packData.modules[module].missingCells =
            (1u << CELLS_PER_MODULE) - 1u;

        packData.modules[module].missingTherms =
            (1u << NUM_THERM_PER_MODULE) - 1u;
    }
}

// Initializies RTOS resources
extern "C" void app_rtos_init(){
  // Mutex Creation
  pack_mutex = osMutexNew(nullptr);
  // Checking if mutex creation failed
  if (pack_mutex == nullptr){
    Error_Handler();
  }
}

extern "C" void app_activateLogging() {
  errorLoggingActive = true;
}

extern "C" void app_deactivateLogging() {
  errorLoggingActive = false;
}

/* ===== RTOS Tasks ===== */

extern "C" void app_ControlTask() {
  validate_inputs(packData, inputs);
  control.control_step(inputs, outputs);
}

extern "C" void app_DataAcquisitionTask() {
  const uint16_t commands[] = {
    LTC6811_RDCVA,
    LTC6811_RDCVB,
    LTC6811_RDCVC,
    LTC6811_RDCVD
  };
  
  // Initialize memory for pack readings
  PackReadings working_pack{};

  for (size_t module = 0; module < NUM_MODULES ; module ++){
    // Setting missing cells to 0000 1111 1111 1111, (we have 12 cells total so one for each cell) because by default, everything should be missing
    working_pack.modules[module].missingCells = (1u << CELLS_PER_MODULE) - 1u;
    // Setting missing therms to missing initially
    working_pack.modules[module].missingTherms = (1u << NUM_THERM_PER_MODULE) - 1u;
  }

  // Allocates memory for data
  uint8_t group_data[NUM_MODULES * 6];

  // Loops through group a,b,c,d
  for (size_t group = 0; group < 4; group++){
    ltc6811_status_t status = ltc6811_read_register_chain(commands[group], NUM_MODULES, group_data, sizeof(group_data), 100);
    if (status != LTC6811_OK){
      // leaves this groups cell marked missing if read fails 
      continue;
    }
    for (size_t module = 0; module < NUM_MODULES; module++)
    {
      for (size_t reading = 0; reading < 3; reading++)
      {
          size_t byte_offset = module * 6 + reading * 2;
          size_t cell_index = group * 3 + reading;
          //combines the low byte and high byte into one uint16_t variable 
          // eg. First byte 0x88 and second byte 0x90 becomes  0x9088 =37000 by shifting leftin and bitwise or'ing the lower second byte
          uint16_t raw_code = ((uint16_t)group_data[byte_offset + 1] << 8) |group_data[byte_offset];
          //Each count is 0.1 miliVolts, so convert it counts to mV
          uint16_t voltage_mV = raw_code/10 ; 
          working_pack.modules[module].cells[cell_index].voltage_mV = voltage_mV;
          // flips the specific reading from missing to available 
          working_pack.modules[module].missingCells &= static_cast<uint16_t> (~(1u << cell_index));
          

      }
    }
  }
  // Aquire lock (wait forever if it is currently locked)
  if (osMutexAcquire(pack_mutex, osWaitForever) != osOK)
  {
    Error_Handler();
    return;
  }
  // load in pack data
  packData = working_pack;

  // Release lock
  if (osMutexRelease(pack_mutex) != osOK){
    Error_Handler();
  }

}

extern "C" void app_ReadCANLines() {
  CAN_message_t msg;

  while (can_bus_read(&MotorCAN, &msg)) {
    parse_motor_can(msg, motorData, HAL_GetTick());
  }

  while (can_bus_read(&DataCAN, &msg)) {
    parse_data_can(msg, canData, HAL_GetTick());
  }
}

extern "C" void app_WriteCANLines() { // Gets called every 100ms
  // Call a function that writes normal telemetry messages onto CAN lines

  if (errorLoggingActive) {
    LogErrors();
  }

  #if defined(FW_BMS)
  can_bus_service(&DataCAN);
  #endif
}

