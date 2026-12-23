#include "app_bridge.h"
#include "can_bus.h"
#include "can_buses.h"
#include "can_parser.hpp"
#include "control.hpp"
#include "validation.hpp"
#include <utility>

ControlLogic control;
BmsInputs    inputs;
BmsOutputs   outputs;
PackReadings packData;

MotorCanData motorData{};
DataCanData  canData{};

extern "C" void app_init() {
  control = ControlLogic();
}

#if defined(FW_BMS)
#include "can_buses.h"
#endif

extern "C" void app_ControlTask() {
  validate_inputs(packData, inputs);
  control.control_step(inputs, outputs);

#if defined(FW_BMS)
    can_bus_service(&DataCAN);
#endif
}

extern "C" void app_DataAcquisitionTask() {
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
}
