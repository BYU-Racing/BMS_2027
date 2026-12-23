// Filename: bms_limits.h
// Desc: Defines limits for battery cells

#pragma once
#include <stdint.h>

#define UPPER_LIM_VOLT 4.4f
#define LOW_LIM_VOLT 3.0f

#define UPPER_LIM_TEMP 50.0f

#define UPPER_LIM_AMPS 100.0f

constexpr uint16_t UPPER_LIM_MILLIVOLT_U16 = static_cast<uint16_t>(UPPER_LIM_VOLT * 1000.0f);
constexpr uint16_t LOW_LIM_MILLIVOLT_U16 = static_cast<uint16_t>(LOW_LIM_VOLT * 1000.0f);
constexpr int16_t UPPER_LIM_TEMP_TENTH_I16 = static_cast<int16_t>(UPPER_LIM_TEMP * 10.0f);
constexpr uint16_t UPPER_LIM_AMPS_U16 = static_cast<uint16_t>(UPPER_LIM_AMPS);