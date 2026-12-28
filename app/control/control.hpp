
#pragma once

#include "safety_circuit.h"
#include <cstdint>


enum {
  BMS_CONTROL_PERIOD_MS = 10,
  BMS_IDLE_RETRY_TICKS  = 100 / BMS_CONTROL_PERIOD_MS
};

typedef enum {
  BMS_STATE_IDLE,
  BMS_STATE_READY,
  BMS_STATE_RUNNING,
  BMS_STATE_CHARGING,
  BMS_STATE_FAULT
} BmsState;

struct BmsInputs {
    /* Connection and sensor-presence status. */
    bool isoSpiConnected;
    bool modulesPresent;
    bool tempSensorsPresent;
    bool voltageSensorsPresent;
    bool canConnected;

    /* True while charging is requested. */
    bool chargingRequested;

    /* Health includes range, validity, and freshness from acquisition/fault checks. */
    bool voltagesBelowMax;
    bool voltagesAboveMin;
    bool tempsBelowMax;
    bool tempsAboveMin;

    /* Manual fault-reset request. */
    bool resetRequested;

    int16_t errorModule;
    int16_t errorVoltageSensor;
    int16_t errorTempSensor;
};

struct BmsOutputs {
    BmsState state;
    /* Requested shutdown-circuit state. */
    bool shutdownCircuitClosed;

    ShutDownReasons reasons{};

    /* True only in Charging after all input checks pass. */
    bool canBalance;
};

/* Persistent state; zero initialization starts in Idle with an immediate check. */
struct BmsContext {
    BmsState state;
    /* Remaining 10 ms steps before the next startup connection check. */
    uint32_t idleRetryTicks;
};

class ControlLogic {
  public:
    ControlLogic();

    /* One 10 ms step; outputs describe the resulting state. */
    void control_step(const BmsInputs& inputs, BmsOutputs& outputs);

  private:
    BmsContext ctx;

    void enter_idle();
    void trigger_fault(ShutDownReasons reasons);
};
