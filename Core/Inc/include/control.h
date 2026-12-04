#pragma once
#include <stdbool.h>
#include <stdint.h>

enum {
    BMS_CONTROL_PERIOD_MS = 10,
    BMS_IDLE_RETRY_TICKS = 100 / BMS_CONTROL_PERIOD_MS
};

typedef enum {
    BMS_STATE_IDLE,
    BMS_STATE_READY,
    BMS_STATE_RUNNING,
    BMS_STATE_CHARGING,
    BMS_STATE_FAULT
} BmsState;

typedef struct {
    /* Connection and sensor-presence status. */
    bool isoSpiConnected;
    bool modulesPresent;
    bool tempSensorsPresent;
    bool voltageSensorsPresent;
    bool canConnected;

    /* True while charging is requested. */
    bool chargingRequested;

    /* Health includes range, validity, and freshness from acquisition/fault checks. */
    bool voltagesGood;
    bool tempsGood;

    /* Manual fault-reset request. */
    bool resetRequested;

} BmsInputs;

typedef struct {
    BmsState state;
    /* Requested shutdown-circuit state. */
    bool shutdownCircuitClosed;

    /* True only in Charging after all input checks pass. */
    bool canBalance;
} BmsOutputs;

/* Persistent state; zero initialization starts in Idle with an immediate check. */
typedef struct {
    BmsState state;
    /* Remaining 10 ms steps before the next startup connection check. */
    uint32_t idleRetryTicks;
} BmsContext;

/* One 10 ms step; outputs describe the resulting state. */
void Control_Step(BmsContext *ctx, const BmsInputs *inputs, BmsOutputs *outputs);
