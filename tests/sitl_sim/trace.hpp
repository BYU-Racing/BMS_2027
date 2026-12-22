#pragma once
#include "bms_data.h"
#include "control.hpp"
#include "pack_constants.h"
#include <ostream>
#include "bms_limits.h"

inline void writePackFields(std::ostream& out, const PackReadings& pack,
                const BmsInputs& in, const BmsOutputs& result) {
    constexpr const char* states[] = {"IDLE", "READY", "RUNNING", "CHARGING", "FAULT"};
    out << std::boolalpha << R"(,"state":")" << states[result.state] << '"'
        << R"(,"canConnected":)" << in.canConnected
        << R"(,"isoSpiConnected":)" << in.isoSpiConnected
        << R"(,"shutdownCircuitClosed":)" << result.shutdownCircuitClosed
        << R"(,"canBalance":)" << result.canBalance << R"(,"modules":[)";
    for (int i = 0; i < NUM_MODULES; ++i) {
        if (i) out << ',';
        out << R"({"mv":[)";
        const auto& module = pack.modules[i];
        const char* reason = nullptr;
        for (int j = 0; j < CELLS_PER_MODULE; ++j) {
            if (j) out << ',';
            if (module.missingCells & (1u << j)) { out << "null"; continue; }
            const auto mv = module.cells[j].voltage_mV;
            out << mv;
            if (mv < LOW_LIM_MILLIVOLT_U16 || mv > UPPER_LIM_MILLIVOLT_U16)
                reason = "Cell voltage out of range";
        }
        out << R"(],"temp_C":[)";
        for (int j = 0; j < NUM_THERM_PER_MODULE; ++j) {
            if (j) out << ',';
            if (module.missingTherms & (1u << j)) { out << "null"; continue; }
            const auto t = module.therms[j].temp_tenth_C;
            out << t / 10.0;
            if (t >= UPPER_LIM_TEMP_TENTH_I16) reason = "Overtemperature";
        }
        if (module.missingCells || module.missingTherms) reason = "Missing measurement";
        if (reason) out << R"(],"status":"fault","reason":")" << reason << R"("})";
        else out << R"(],"status":"ok"})";
    }
    out << ']';
}
