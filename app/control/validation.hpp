// Filename:  validation.hpp
// Desc:      Header for input validations
// Author:    Blake Hill

#pragma once

#include "bms_data.h"
#include "control.hpp"

// Takes in PackReadings and changes BmsInputs based on it
void validate_inputs(const PackReadings &pack, BmsInputs &inputs);