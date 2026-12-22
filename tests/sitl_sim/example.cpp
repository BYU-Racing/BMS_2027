// Host example: trace an injected missing voltage and the subsequent reset.
#include "trace.hpp"
#include "validation.hpp"
#include <fstream>
#include <iostream>

extern "C" void TriggerShutdown(ShutDownReason reason) {
    std::cerr << "Shutdown requested, reason " << reason << '\n';
}

void writeFrame(std::ostream& out, int ms, const PackReadings& pack,
                const BmsInputs& in, const BmsOutputs& result) {
    out << R"({"t_ms":)" << ms;
    writePackFields(out, pack, in, result);
    out << "}\n" << std::flush;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: example output.jsonl\n";
        return 1;
    }
    std::ofstream trace(argv[1]);
    if (!trace) return 1;
    PackReadings pack{};
    for (auto& module : pack.modules) {
        for (auto& cell : module.cells) cell.voltage_mV = 3700;
        for (auto& temp : module.therms) temp.temp_tenth_C = 250;
    }

    ControlLogic control;
    BmsInputs in{};
    BmsOutputs result{};
    in.canConnected = in.isoSpiConnected = in.modulesPresent = true;
    for (int ms = 0; ms <= 6000; ms += BMS_CONTROL_PERIOD_MS) {
        pack.modules[4].missingCells = (ms >= 2000 && ms < 4000) ? (1u << 6) : 0;
        validate_inputs(pack, in);
        in.resetRequested = ms == 5000;
        control.control_step(in, result);
        writeFrame(trace, ms, pack, in, result);
    }
    return trace ? 0 : 1;
}
