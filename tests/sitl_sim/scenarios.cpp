#include "sim.hpp"
#include "bms_limits.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

static void check(bool ok, const char* description) {
  if (!ok) throw std::runtime_error(description);
}

/* ======== Scenarios ======== */

static void combined(Sim& sim) {
  if (sim.ms == 2000) sim.connect(false);
  if (sim.ms == 3000) sim.connect(true);
  if (sim.ms % 500 == 0) {
    sim.pack.modules[4].cells[6].voltage_mV += 3;
    check(sim.logPack(), "Pack log failed");
  }
  if (sim.ms % 500 == 0 && sim.inputs.canConnected) {
    CAN_message_t frame{};
    sim.inject(MotorCAN, {0, {}, 1, {1}});
    check(sim.receive(MotorCAN, frame) && frame.buf[0] == 1, "Start switch missing");
    check(sim.send(DataCAN, frame), "Forward failed");
  }
  sim.inputs.resetRequested = sim.ms == 4000;
  // Outputs and pin observations here are from the previous 10 ms step.
  if (sim.ms == 2000 + BMS_CONTROL_PERIOD_MS)
    check(sim.outputs.state == BMS_STATE_FAULT && errorLoggingActive &&
          shutdownReasons.reasons == (1u << BMSFAULT), "Expected CAN loss shutdown");
  if (sim.ms == 4000 + 3 * BMS_CONTROL_PERIOD_MS)
    check(sim.outputs.state == BMS_STATE_RUNNING && !board.pa1 &&
          sim.outputs.reasons.reasons == 0 && shutdownReasons.reasons == (1u << BMSFAULT),
          "Reset should clear the controller mask but preserve PA1 and the last trip");
}

static void flash(Sim& sim) {
  if (sim.ms == 1000) board.writeProtected = true;
  if (sim.ms == 1500) board.writeProtected = false;
  if (sim.ms == 2500) {
    const auto before = sim.storage.get_current_addr();
    check(sim.restartFlash() && sim.storage.get_current_addr() == before, "Recovery failed");
  } else if (sim.ms < 3000) {
    FlashData data{uint32_t(sim.ms), 3720, 3670, 32, 25, 15, 0, 0};
    check(sim.write(data) != board.writeProtected, "Unexpected program result");
  }
}

static void can(Sim& sim) {
  if (sim.ms == 500) DataCAN.hfdcan->blocked = true;
  if (sim.ms == 1500) DataCAN.hfdcan->blocked = false;
  if (sim.ms % 200 == 0) {
    sim.inject(MotorCAN, {3, {}, 2, {0x34, 0x12}});
    CAN_message_t frame{};
    check(sim.receive(MotorCAN, frame) && sim.send(DataCAN, frame), "CAN forwarding failed");
  }
  if (sim.ms == 2500) {
    for (int i = 0; i < CAN_RX_SIZE; ++i)
      sim.inject(DataCAN, {0x456, {}, 1, {uint8_t(i)}});
    check(DataCAN.rx_overflow == 1, "Expected a dropped frame");
  }
  if (sim.ms >= 2600) {
    CAN_message_t frame{};
    sim.receive(DataCAN, frame);
  }
}

// Synthetic sequence numbers make dropped or reordered transmissions visible.
static void can_tx(Sim& sim) {
  constexpr int period = 100, stall = 500, resume = stall + CAN_TX_SIZE * period;
  auto& tx = *DataCAN.hfdcan;
  if (sim.ms == 0) {
    uint8_t bytes[9]{};
    check(!can_bus_send(&DataCAN, 0x800, bytes, 1) &&
          !can_bus_send(&DataCAN, 1, bytes, sizeof(bytes)) &&
          !can_bus_send(&DataCAN, 1, nullptr, 1), "Invalid TX accepted");
    check(can_bus_send(&MotorCAN, 0, nullptr, 0) && MotorCAN.hfdcan->tx == 1,
          "Empty MotorCAN frame failed");
  }
  // One ring slot stays empty. The last send during the stall must fail.
  if (sim.ms == stall) tx.blocked = true;
  if (sim.ms == resume - 50) tx.blocked = false;
  if (sim.ms == resume) {
    check(tx.tx == stall / period, "Transmitted during stall");
    return; // Let the periodic service drain the queue without another write.
  }
  if (sim.ms == resume + BMS_CONTROL_PERIOD_MS)
    check(tx.tx == resume / period - 1 && DataCAN.tx_head == DataCAN.tx_tail, "TX retry failed");
  if (sim.ms % period != 0) return;

  const uint8_t payload[8] = {uint8_t(sim.ms / period), 1, 2, 3, 4, 5, 6, 0xff};
  const bool accepted = can_bus_send(&DataCAN, 0x7ff, payload, sizeof(payload));
  check(accepted == (sim.ms != resume - period), "Unexpected TX queue result");
}

static void shutdown(Sim& sim) {
  if (sim.ms == 1000) TriggerShutdown({1u << OVERTEMPERATURE});
  if (sim.ms == 2000) {
    check(errorLoggingActive && !board.pa1, "Shutdown failed to activate logging");
    app_deactivateLogging();
    SafetyCircuit_Init();
  }
  if (sim.ms == 2500) check(!errorLoggingActive && board.pa1, "Logging did not stop");
  constexpr uint8_t mask = (1u << MISSINGDATA) | (1u << OVERCURRENTDEVICE);
  if (sim.ms == 3000) TriggerShutdown({mask});
  if (sim.ms == 3000 + BMS_CONTROL_PERIOD_MS)
    check(!board.pa1 && board.trips == 2 && errorLoggingActive && shutdownReasons.reasons == mask, "Wrong shutdown mask");
}

static void multiple_faults(Sim& sim) {
  if (sim.ms == 1000) {
    check(sim.outputs.state == BMS_STATE_RUNNING, "Expected healthy pack before injection");
    sim.pack.modules[0].cells[0].voltage_mV = UPPER_LIM_MILLIVOLT_U16 + 1;
    sim.pack.modules[1].cells[0].voltage_mV = LOW_LIM_MILLIVOLT_U16 - 1;
    sim.pack.modules[2].therms[0].temp_tenth_C = UPPER_LIM_TEMP_TENTH_I16;
    sim.pack.modules[3].missingCells = 1;
  }
  if (sim.ms == 1000 + BMS_CONTROL_PERIOD_MS) {
    constexpr auto expected = (1u << OVERVOLTAGE) | (1u << UNDERVOLTAGE) |
                              (1u << OVERTEMPERATURE) | (1u << MISSINGDATA);
    check(sim.outputs.reasons.reasons == expected && shutdownReasons.reasons == expected &&
          !board.pa1 && board.trips == 1 && errorLoggingActive, "Expected one trip with four reasons");
  }
}

static void overheating(Sim& sim) {
  if (sim.ms == 2000) {
    check(sim.outputs.state == BMS_STATE_RUNNING, "Expected RUNNING before overheating");
    sim.pack.modules[4].therms[2].temp_tenth_C = 750;
  }
  if (sim.ms == 2000 + BMS_CONTROL_PERIOD_MS)
    check(!sim.inputs.tempsBelowMax && sim.outputs.state == BMS_STATE_FAULT && !board.pa1 &&
          shutdownReasons.reasons == (1u << OVERTEMPERATURE),
          "Expected overtemperature shutdown");
}

/* ======== END Scenarios ======== */


struct Scenario {
    const char* name;
    int         devices;
    int         durationMs;
    void (*tick)(Sim&);
};

static const Scenario scenarios[] = {{"combined", All, 5500, combined},
                                     {"flash", Flash, 5500, flash},
                                     {"can", CAN, 5500, can},
                                     {"can_tx", CAN, 1500 + CAN_TX_SIZE * 100, can_tx},
                                     {"shutdown", Shutdown, 5500, shutdown},
                                     {"multiple_faults", Pack | Shutdown, 3000, multiple_faults},
                                     {"overheating", Pack | Shutdown, 3500, overheating}};

int main(int argc, char** argv) try {
  const std::string choice = argc > 1 ? argv[1] : "all";
  const bool        live   = argc == 3 && std::string(argv[2]) == "--live";
  check(argc <= 2 || live, "Usage: sitl [scenario] [--live]");
  const std::filesystem::path dir = SITL_OUTPUT;
  std::filesystem::create_directories(dir);
  std::ofstream bundle;
  if (choice == "all") {
    bundle.open(dir / "runs.js.tmp");
    bundle << "window.sitlRuns = {};\n";
  }
  bool matched = false;
  for (const auto& scenario : scenarios) {
    if (choice != "all" && choice != scenario.name) continue;
    matched            = true;
    const auto    path = dir / (std::string(scenario.name) + ".jsonl");
    std::ofstream trace(path);
    Sim           sim(trace, scenario.devices);
    std::cout << path << std::endl;
    while (sim.ms <= scenario.durationMs) {
      scenario.tick(sim);
      sim.step();
      if (live) std::this_thread::sleep_for(std::chrono::milliseconds(BMS_CONTROL_PERIOD_MS));
    }
    trace.close();
    check(bool(trace), "Trace write failed");
    if (choice == "all") {
      bundle << "sitlRuns[" << std::quoted(scenario.name) << "] = [\n";
      std::ifstream input(path);
      check(bool(input), "Cannot read trace");
      for (std::string line; std::getline(input, line);)
        bundle << line << ",\n";
      bundle << "];\n";
      check(bool(bundle), "Cannot save dashboard examples");
    }
  }
  check(matched, "Unknown scenario. Choose all or a name from scenarios.cpp.");
  if (choice == "all") {
    bundle.close();
    check(bool(bundle), "Cannot close dashboard examples");
    std::filesystem::rename(dir / "runs.js.tmp", dir / "runs.js");
  }
} catch (const std::exception& error) {
  std::cerr << error.what() << '\n';
  return 1;
}
