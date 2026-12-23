#include <catch2/catch_test_macros.hpp>
#include <initializer_list>

#include "control.hpp"

namespace {
unsigned shutdownCalls = 0;
ShutDownReason lastShutdownReason = BMSFAULT;

BmsInputs healthy_inputs() {
    BmsInputs inputs{};
    inputs.isoSpiConnected = true;
    inputs.canConnected = true;
    inputs.modulesPresent = true;
    inputs.tempSensorsPresent = true;
    inputs.voltageSensorsPresent = true;
    inputs.voltagesGood = true;
    inputs.tempsGood = true;
    return inputs;
}

struct ControlFixture {
    ControlLogic control;
    BmsInputs inputs = healthy_inputs();
    BmsOutputs outputs{};

    ControlFixture() {
        shutdownCalls = 0;
        lastShutdownReason = BMSFAULT;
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
        REQUIRE(shutdownCalls == 0);
    }

    void check_outputs(BmsState state) {
        CHECK(outputs.state == state);
        CHECK(outputs.shutdownCircuitClosed ==
              (state == BMS_STATE_READY || state == BMS_STATE_RUNNING ||
               state == BMS_STATE_CHARGING));
        CHECK(outputs.canBalance == (state == BMS_STATE_CHARGING));
    }

    void check_fault() {
        check_outputs(BMS_STATE_FAULT);
        CHECK(shutdownCalls == 1);
        CHECK(lastShutdownReason == BMSFAULT);
    }
};

struct HealthFlag {
    const char* name;
    bool BmsInputs::*member;
};

const HealthFlag healthFlags[] = {
    {"isoSPI", &BmsInputs::isoSpiConnected},
    {"CAN", &BmsInputs::canConnected},
    {"modules", &BmsInputs::modulesPresent},
    {"temperature sensors", &BmsInputs::tempSensorsPresent},
    {"voltage sensors", &BmsInputs::voltageSensorsPresent},
    {"voltage health", &BmsInputs::voltagesGood},
    {"temperature health", &BmsInputs::tempsGood},
};
} // namespace

// Host substitute: record shutdown requests without linking GPIO or FreeRTOS.
extern "C" void TriggerShutdown(ShutDownReason reason) {
    ++shutdownCalls;
    lastShutdownReason = reason;
}

TEST_CASE_METHOD(ControlFixture, "Constructor starts Idle and checks immediately", "[control][idle]") {
    step();
    check_outputs(BMS_STATE_READY);
    CHECK(shutdownCalls == 0);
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
    CHECK(shutdownCalls == 0);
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
    CHECK(shutdownCalls == 0);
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
    CHECK(shutdownCalls == 0);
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
            check_fault();
        }
    }
    SECTION("All modules and sensors missing") {
        inputs.modulesPresent = false;
        inputs.tempSensorsPresent = false;
        inputs.voltageSensorsPresent = false;
        step();
        check_fault();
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
    CHECK(shutdownCalls == 0);
}

TEST_CASE_METHOD(ControlFixture, "Operating states fault on every lost health input", "[control][fault]") {
    for (BmsState state : {BMS_STATE_READY, BMS_STATE_RUNNING, BMS_STATE_CHARGING}) {
        for (const auto& flag : healthFlags) {
            DYNAMIC_SECTION("State " << state << ": " << flag.name) {
                reach(state);
                inputs.*(flag.member) = false;
                step();
                check_fault();
            }
        }
        DYNAMIC_SECTION("State " << state << ": both readings bad") {
            reach(state);
            inputs.voltagesGood = false;
            inputs.tempsGood = false;
            step();
            check_fault();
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
            CHECK(shutdownCalls == 0);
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
            CHECK(shutdownCalls == 0);
        }
    }
}

TEST_CASE_METHOD(ControlFixture, "Health failures take priority over charge request changes", "[control][fault]") {
    for (BmsState state : {BMS_STATE_RUNNING, BMS_STATE_CHARGING}) {
        DYNAMIC_SECTION("Starting state " << state) {
            reach(state);
            inputs.chargingRequested = !inputs.chargingRequested;
            inputs.voltagesGood = false;
            step();
            check_fault();
        }
    }
}

TEST_CASE_METHOD(ControlFixture, "Fault stays latched until reset", "[control][fault]") {
    inputs.voltagesGood = false;
    step();
    check_fault();
    inputs = healthy_inputs();
    for (int tick = 0; tick < 3; ++tick) {
        step();
        check_fault();
    }
    inputs.resetRequested = true;
    step();
    check_outputs(BMS_STATE_IDLE);
    CHECK(shutdownCalls == 1);
    inputs.resetRequested = false;
    step();
    check_outputs(BMS_STATE_READY);
    CHECK(shutdownCalls == 1);
}

TEST_CASE_METHOD(ControlFixture, "Reset rechecks persistent faults", "[control][fault]") {
    inputs.tempsGood = false;
    step();
    check_fault();
    inputs.resetRequested = true;
    step();
    check_outputs(BMS_STATE_IDLE);
    inputs.resetRequested = false;
    step();
    check_outputs(BMS_STATE_FAULT);
    CHECK(shutdownCalls == 2);
}
