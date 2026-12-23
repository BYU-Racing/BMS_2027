// Filename:  validation.hpp
// Desc:      BMS data input validations
// Author:    Blake Hill

#include "validation.hpp"
#include "bms_limits.h"

void validate_inputs(const PackReadings& pack, BmsInputs& inputs) {
  // Defaults
  inputs.voltagesBelowMax      = true;
  inputs.voltagesAboveMin      = true;
  inputs.tempsBelowMax         = true;
  inputs.tempsAboveMin         = true;
  inputs.tempsGood             = true;
  inputs.voltageSensorsPresent = true;
  inputs.tempSensorsPresent    = true;

  // Check each module
  for (const ModuleReadings& module : pack.modules) {

    // Check each cell's voltage
    for (const CellReading& cell : module.cells) {
      if (cell.voltage_mV > UPPER_LIM_MILLIVOLT_U16) {
        inputs.voltagesBelowMax = false;
      }
      if (cell.voltage_mV < LOW_LIM_MILLIVOLT_U16) {
        inputs.voltagesAboveMin = false;
      }
    }

    // Check each thermistor's temperature
    for (const TempReading& temp : module.therms) {
      if (temp.temp_tenth_C >= UPPER_LIM_TEMP_TENTH_I16) {
        inputs.tempsBelowMax = false;
      }
    }

    // Check if any sensors are not working
    if (inputs.voltageSensorsPresent) {
      inputs.voltageSensorsPresent = !module.missingCells;
    }
    if (inputs.tempSensorsPresent) {
      inputs.tempSensorsPresent = !module.missingTherms;
    }
  }
}