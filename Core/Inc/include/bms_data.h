#pragma once

#include <stdbool.h>
#include <stdint.h>

/* Pack layout: nine modules with twelve cell readings each. */
enum {
    BMS_MODULE_COUNT = 9,
    BMS_CELLS_PER_MODULE = 12
};

typedef struct {
    /* Cell voltage in millivolts. */
    uint16_t voltage_mV;
    /* Sample validity for acquisition/FSM use. */
    bool valid;
} CellReading;

typedef struct {
    CellReading cells[BMS_CELLS_PER_MODULE];
} ModuleReadings;

typedef struct {
    /* Complete pack snapshot in module/cell order. */
    ModuleReadings modules[BMS_MODULE_COUNT];
} PackReadings;
