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
  inputs.voltageSensorsPresent = true;
  inputs.tempSensorsPresent    = true;
  //Keep track of which module to report when faults occur.
  int16_t ModuleIndex = 0;
  // Check each module
  for (const ModuleReadings& module : pack.modules) {

    // Check each cell's voltage
    for (int i = 0; i < CELLS_PER_MODULE; ++i) {
      if (module.missingCells & (1u << i)) continue;
      const auto& cell = module.cells[i];
      if (cell.voltage_mV > UPPER_LIM_MILLIVOLT_U16) {
        inputs.voltagesBelowMax = false;
        // Save the module and sensor index for error reporting
        inputs.errorModule = ModuleIndex;
        inputs.errorVoltageSensor = i;
      }
      if (cell.voltage_mV < LOW_LIM_MILLIVOLT_U16) {
        inputs.voltagesAboveMin = false;
        // Save the module and sensor index for error reporting
        inputs.errorModule = ModuleIndex;
        inputs.errorVoltageSensor = i;
      }
    }

    // Check each thermistor's temperature
    for (int i = 0; i < NUM_THERM_PER_MODULE; ++i) {
      if (module.missingTherms & (1u << i)) continue;
      const auto& temp = module.therms[i];
      if (temp.temp_tenth_C >= UPPER_LIM_TEMP_TENTH_I16) {
        inputs.tempsBelowMax = false;
        // Save the module and sensor index for error reporting
        inputs.errorModule = ModuleIndex;
        inputs.errorTempSensor = i;
      }
    }

    // Check if any sensors are not working
    if (inputs.voltageSensorsPresent) {
      inputs.voltageSensorsPresent = !module.missingCells;
    }
    if (inputs.tempSensorsPresent) {
      inputs.tempSensorsPresent = !module.missingTherms;
    }
  ModuleIndex++;
  }
}
