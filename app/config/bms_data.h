#pragma once

#include <stdint.h>
#include "pack_constants.h"

/* Pack layout: nine modules with twelve cell and ten thermistor readings each. */
typedef struct {
    /* Cell voltage in millivolts. */
    uint16_t voltage_mV;
} CellReading;

typedef struct {
  // Temperature in 0.1C
  int16_t temp_tenth_C;
} TempReading;

typedef struct {
    CellReading cells[CELLS_PER_MODULE];
    TempReading therms[NUM_THERM_PER_MODULE];

    // Bitmasks of missing cell/thermistor readings, Little endian (bit 0 = first). 1 = missing
    uint16_t missingCells;
    uint16_t missingTherms;
} ModuleReadings;

typedef struct {
    /* Complete pack snapshot in module/cell order. */
    ModuleReadings modules[NUM_MODULES];
} PackReadings;
