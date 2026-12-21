// Host example: trace an injected missing voltage and the subsequent reset.
#include "trace.hpp"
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
    for (auto& module : pack.modules)
        for (auto& cell : module.cells) cell = {3700, true};

    ControlLogic control;
    BmsInputs in{};
    BmsOutputs result{};
    in.canConnected = in.isoSpiConnected = in.modulesPresent = true;
    in.tempSensorsPresent = in.voltageSensorsPresent = in.tempsGood = true;
    for (int ms = 0; ms <= 6000; ms += BMS_CONTROL_PERIOD_MS) {
        pack.modules[4].cells[6].valid = ms < 2000 || ms >= 4000;
        in.voltagesGood = pack.modules[4].cells[6].valid;
        in.resetRequested = ms == 5000;
        control.control_step(in, result);
        writeFrame(trace, ms, pack, in, result);
    }
    return trace ? 0 : 1;
}
