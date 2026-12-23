#include <catch2/catch_test_macros.hpp>
#include <initializer_list>

#include "sim.hpp"
#include "validation.hpp"
#include "bms_limits.h"

namespace {

BmsInputs healthy_inputs() {
    BmsInputs inputs{};
    inputs.isoSpiConnected = true;
    inputs.canConnected = true;
    inputs.modulesPresent = true;
    inputs.tempSensorsPresent = true;
    inputs.voltageSensorsPresent = true;
    inputs.voltagesBelowMax = inputs.voltagesAboveMin = true;
    inputs.tempsBelowMax = inputs.tempsAboveMin = true;
    return inputs;
}

struct ControlFixture {
    ControlLogic control;
    BmsInputs inputs = healthy_inputs();
    BmsOutputs outputs{};

    ControlFixture() {
        board.reset();
        SafetyCircuit_Init();
    }

    void step() { control.control_step(inputs, outputs); }

    // Reach states through the public API; the context stays private.
    void reach(BmsState state) {
        inputs.chargingRequested = state == BMS_STATE_CHARGING;
        step();
        REQUIRE(outputs.state == BMS_STATE_READY);
        if (state != BMS_STATE_READY) {
            step();
            REQUIRE(outputs.state == state);
        }
        REQUIRE(board.trips == 0);
    }

    void check_outputs(BmsState state) {
        CHECK(outputs.state == state);
        CHECK(outputs.shutdownCircuitClosed ==
              (state == BMS_STATE_READY || state == BMS_STATE_RUNNING ||
               state == BMS_STATE_CHARGING));
        CHECK(outputs.canBalance == (state == BMS_STATE_CHARGING));
    }

    void check_fault(unsigned expected) {
        check_outputs(BMS_STATE_FAULT);
        CHECK(board.trips == 1);
        CHECK_FALSE(board.pa1);
        CHECK(errorLoggingActive);
        CHECK(shutdownReasons.reasons == expected);
        CHECK(outputs.reasons.reasons == expected);
    }
};

struct HealthFlag {
    const char* name;
    bool BmsInputs::*member;
    ShutDownReason reason;
};

const HealthFlag healthFlags[] = {
    {"isoSPI", &BmsInputs::isoSpiConnected, BMSFAULT},
    {"CAN", &BmsInputs::canConnected, BMSFAULT},
    {"modules", &BmsInputs::modulesPresent, MISSINGDATA},
    {"temperature sensors", &BmsInputs::tempSensorsPresent, MISSINGDATA},
    {"voltage sensors", &BmsInputs::voltageSensorsPresent, MISSINGDATA},
    {"high voltage", &BmsInputs::voltagesBelowMax, OVERVOLTAGE},
    {"low voltage", &BmsInputs::voltagesAboveMin, UNDERVOLTAGE},
    {"high temperature", &BmsInputs::tempsBelowMax, OVERTEMPERATURE},
    {"low temperature", &BmsInputs::tempsAboveMin, UNDERTEMPERATURE},
};
} // namespace

TEST_CASE_METHOD(ControlFixture, "Shutdown activates logging and retains the mask until the next trip", "[shutdown]") {
    REQUIRE(board.pa1);
    REQUIRE_FALSE(errorLoggingActive);
    constexpr uint8_t mask = (1u << UNDERVOLTAGE) | (1u << OVERTEMPERATURE);
    TriggerShutdown({mask});
    CHECK_FALSE(board.pa1);
    CHECK(errorLoggingActive);
    CHECK(shutdownReasons.reasons == mask);

    app_deactivateLogging();
    CHECK_FALSE(errorLoggingActive);
    CHECK_FALSE(board.pa1);
    CHECK(shutdownReasons.reasons == mask);
    TriggerShutdown({1u << MISSINGDATA});
    CHECK(errorLoggingActive);
    CHECK(shutdownReasons.reasons == (1u << MISSINGDATA));
}

TEST_CASE_METHOD(ControlFixture, "Constructor starts Idle and checks immediately", "[control][idle]") {
    step();
    check_outputs(BMS_STATE_READY);
    CHECK(board.trips == 0);
}

TEST_CASE_METHOD(ControlFixture, "Pack validation identifies the failing limit or sensor", "[validation][fault]") {
    PackReadings pack{};
    for (auto& module : pack.modules)
        for (auto& cell : module.cells) cell.voltage_mV = LOW_LIM_MILLIVOLT_U16;
    auto& module = pack.modules[4];
    auto& mv = module.cells[6].voltage_mV;
    auto& temp = module.therms[2].temp_tenth_C;
    mv = UPPER_LIM_MILLIVOLT_U16;
    temp = UPPER_LIM_TEMP_TENTH_I16 - 1;
    validate_inputs(pack, inputs);
    step();
    REQUIRE(outputs.state == BMS_STATE_READY);
    REQUIRE(outputs.reasons.reasons == 0);

    ShutDownReason expected = MISSINGDATA;
    SECTION("Cell over maximum") { ++mv; expected = OVERVOLTAGE; }
    SECTION("Cell below minimum") { mv = LOW_LIM_MILLIVOLT_U16 - 1; expected = UNDERVOLTAGE; }
    SECTION("Thermistor at maximum") { ++temp; expected = OVERTEMPERATURE; }
    SECTION("Missing voltage") { module.missingCells = 1u << 6; mv = 0; }
    SECTION("Missing temperature") { module.missingTherms = 1u << 2; ++temp; }
    validate_inputs(pack, inputs);
    step();
    check_fault(1u << expected);
}

TEST_CASE_METHOD(ControlFixture, "Idle waits for both connections", "[control][idle]") {
    SECTION("Neither connected") {
        inputs.isoSpiConnected = false;
        inputs.canConnected = false;
    }
    SECTION("isoSPI missing") { inputs.isoSpiConnected = false; }
    SECTION("CAN missing") { inputs.canConnected = false; }
    for (int tick = 0; tick < 2 * BMS_IDLE_RETRY_TICKS + 1; ++tick) {
        step();
        check_outputs(BMS_STATE_IDLE);
    }
    CHECK(board.trips == 0);
}

TEST_CASE_METHOD(ControlFixture, "Idle retries exactly at the configured interval", "[control][idle]") {
    SECTION("Both connections missing") {
        inputs.isoSpiConnected = false;
        inputs.canConnected = false;
    }
    SECTION("isoSPI missing") { inputs.isoSpiConnected = false; }
    SECTION("CAN missing") { inputs.canConnected = false; }

    // Exercise two consecutive unsuccessful retry periods, then reconnect.
    for (int period = 0; period < 2; ++period) {
        step();
        check_outputs(BMS_STATE_IDLE);
        for (int tick = 1; tick < BMS_IDLE_RETRY_TICKS; ++tick) {
            step();
            check_outputs(BMS_STATE_IDLE);
        }
    }
    inputs = healthy_inputs();
    step();
    check_outputs(BMS_STATE_READY);
    CHECK(board.trips == 0);
}

TEST_CASE_METHOD(ControlFixture, "Reconnection waits for the scheduled retry", "[control][idle]") {
    inputs.canConnected = false;
    step();
    inputs.canConnected = true;
    for (int tick = 1; tick < BMS_IDLE_RETRY_TICKS; ++tick) {
        step();
        check_outputs(BMS_STATE_IDLE);
    }
    step();
    check_outputs(BMS_STATE_READY);
    CHECK(board.trips == 0);
}

TEST_CASE_METHOD(ControlFixture, "Idle faults on missing sensors or bad readings after connection", "[control][idle][fault]") {
    for (const auto& flag : healthFlags) {
        if (flag.member == &BmsInputs::isoSpiConnected ||
            flag.member == &BmsInputs::canConnected) {
            continue;
        }
        DYNAMIC_SECTION(flag.name) {
            inputs.*(flag.member) = false;
            step();
            check_fault(1u << flag.reason);
        }
    }
    SECTION("All modules and sensors missing") {
        inputs.modulesPresent = false;
        inputs.tempSensorsPresent = false;
        inputs.voltageSensorsPresent = false;
        step();
        check_fault(1u << MISSINGDATA);
    }
}

TEST_CASE_METHOD(ControlFixture, "Ready selects Running or Charging", "[control][ready]") {
    reach(BMS_STATE_READY);
    SECTION("Charging requested") {
        inputs.chargingRequested = true;
        step();
        check_outputs(BMS_STATE_CHARGING);
    }
    SECTION("No charging request") {
        step();
        check_outputs(BMS_STATE_RUNNING);
    }
    CHECK(board.trips == 0);
}

TEST_CASE_METHOD(ControlFixture, "Operating states fault on every lost health input", "[control][fault]") {
    for (BmsState state : {BMS_STATE_READY, BMS_STATE_RUNNING, BMS_STATE_CHARGING}) {
        for (const auto& flag : healthFlags) {
            DYNAMIC_SECTION("State " << state << ": " << flag.name) {
                reach(state);
                inputs.*(flag.member) = false;
                step();
                check_fault(1u << flag.reason);
            }
        }
        DYNAMIC_SECTION("State " << state << ": both readings bad") {
            reach(state);
            inputs.voltagesBelowMax = false;
            inputs.tempsBelowMax = false;
            step();
            check_fault((1u << OVERVOLTAGE) | (1u << OVERTEMPERATURE));
        }
    }
}

TEST_CASE_METHOD(ControlFixture, "Running and Charging remain stable with healthy inputs", "[control]") {
    for (BmsState state : {BMS_STATE_RUNNING, BMS_STATE_CHARGING}) {
        DYNAMIC_SECTION("State " << state) {
            reach(state);
            for (int tick = 0; tick < 3; ++tick) {
                step();
                check_outputs(state);
            }
            CHECK(board.trips == 0);
        }
    }
}

TEST_CASE_METHOD(ControlFixture, "Changing charge request returns through Idle and Ready", "[control]") {
    for (BmsState state : {BMS_STATE_RUNNING, BMS_STATE_CHARGING}) {
        DYNAMIC_SECTION("Starting state " << state) {
            reach(state);
            inputs.chargingRequested = !inputs.chargingRequested;
            step();
            check_outputs(BMS_STATE_IDLE);
            step();
            check_outputs(BMS_STATE_READY);
            step();
            check_outputs(state == BMS_STATE_RUNNING ? BMS_STATE_CHARGING : BMS_STATE_RUNNING);
            CHECK(board.trips == 0);
        }
    }
}

TEST_CASE_METHOD(ControlFixture, "Health failures take priority over charge request changes", "[control][fault]") {
    for (BmsState state : {BMS_STATE_RUNNING, BMS_STATE_CHARGING}) {
        DYNAMIC_SECTION("Starting state " << state) {
            reach(state);
            inputs.chargingRequested = !inputs.chargingRequested;
            inputs.voltagesBelowMax = false;
            step();
            check_fault(1u << OVERVOLTAGE);
        }
    }
}

TEST_CASE_METHOD(ControlFixture, "Fault stays latched until reset", "[control][fault]") {
    inputs.voltagesBelowMax = false;
    step();
    check_fault(1u << OVERVOLTAGE);
    inputs = healthy_inputs();
    for (int tick = 0; tick < 3; ++tick) {
        step();
        check_fault(1u << OVERVOLTAGE);
    }
    inputs.resetRequested = true;
    step();
    check_outputs(BMS_STATE_IDLE);
    CHECK(outputs.reasons.reasons == 0);
    CHECK(shutdownReasons.reasons == (1u << OVERVOLTAGE));
    CHECK(board.trips == 1);
    inputs.resetRequested = false;
    step();
    check_outputs(BMS_STATE_READY);
    CHECK(board.trips == 1);
    inputs.voltagesAboveMin = false;
    step();
    CHECK(board.trips == 2);
    CHECK(shutdownReasons.reasons == (1u << UNDERVOLTAGE));
}

TEST_CASE_METHOD(ControlFixture, "Reset rechecks persistent faults", "[control][fault]") {
    inputs.tempsBelowMax = false;
    step();
    check_fault(1u << OVERTEMPERATURE);
    inputs.resetRequested = true;
    step();
    check_outputs(BMS_STATE_IDLE);
    inputs.resetRequested = false;
    step();
    check_outputs(BMS_STATE_FAULT);
    CHECK(board.trips == 2);
}
