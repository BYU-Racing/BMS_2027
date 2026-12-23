// Host example: trace an injected missing voltage and the subsequent reset.
#include "sim.hpp"
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: example output.jsonl\n";
        return 1;
    }
    std::ofstream trace(argv[1]);
    if (!trace) return 1;
    Sim sim(trace, Pack);
    while (sim.ms <= 6000) {
        sim.pack.modules[4].missingCells = (sim.ms >= 2000 && sim.ms < 4000) ? (1u << 6) : 0;
        sim.inputs.resetRequested = sim.ms == 5000;
        sim.step();
    }
    return trace ? 0 : 1;
}
