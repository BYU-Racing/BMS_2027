#pragma once
#include "bms_data.h"
#include "control.hpp"
#include "pack_constants.h"
#include <ostream>

inline void writePackFields(std::ostream& out, const PackReadings& pack,
                const BmsInputs& in, const BmsOutputs& result,
                const int (*temperatures)[NUM_THERM_PER_MOD] = nullptr) {
    constexpr const char* states[] = {"IDLE", "READY", "RUNNING", "CHARGING", "FAULT"};
    out << std::boolalpha << R"(,"state":")" << states[result.state] << '"'
        << R"(,"canConnected":)" << in.canConnected
        << R"(,"isoSpiConnected":)" << in.isoSpiConnected
        << R"(,"shutdownCircuitClosed":)" << result.shutdownCircuitClosed
        << R"(,"canBalance":)" << result.canBalance << R"(,"modules":[)";
    for (int i = 0; i < BMS_MODULE_COUNT; ++i) {
        if (i) out << ',';
        out << R"({"mv":[)";
        bool valid = true;
        for (int j = 0; j < BMS_CELLS_PER_MODULE; ++j) {
            if (j) out << ',';
            const auto& cell = pack.modules[i].cells[j];
            valid &= cell.valid;
            if (cell.valid) out << cell.voltage_mV;
            else out << "null";
        }
        out << R"(],"temp_C":[)";
        for (int j = 0; j < NUM_THERM_PER_MOD; ++j)
            out << (j ? "," : "") << (temperatures ? temperatures[i][j] : 25 + (i + j) % 6);
        out << (valid ? R"(],"status":"ok"})" : R"(],"status":"fault","reason":"Missing voltage"})");
    }
    out << ']';
}
