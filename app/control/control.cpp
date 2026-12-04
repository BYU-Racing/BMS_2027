#include "control.hpp"
#include "SafetyCircuit.h"

static bool connections_ready(const BmsInputs &inputs) {
    return inputs.isoSpiConnected && inputs.canConnected;
}

static bool operating_inputs_good(const BmsInputs &inputs) {
    return connections_ready(inputs) && inputs.modulesPresent &&
           inputs.tempSensorsPresent && inputs.voltageSensorsPresent &&
           inputs.voltagesGood && inputs.tempsGood;
}

ControlLogic::ControlLogic(BmsContext ctx) : ctx(ctx) {

}

void ControlLogic::enter_idle() {
    ctx.state = BMS_STATE_IDLE;
    ctx.idleRetryTicks = 0;
}

void ControlLogic::trigger_fault(ShutDownReason reason) {
  ctx.state = BMS_STATE_FAULT;
  TriggerShutdown(reason);
}

void ControlLogic::control_step(const BmsInputs &inputs, BmsOutputs &outputs) {
    // Previous state and output logic, retained for comparison.
    switch (ctx.state) {
        case BMS_STATE_IDLE:
            if (ctx.idleRetryTicks > 0) {
                ctx.idleRetryTicks--;
                break;
            }

            if (!connections_ready(inputs)) {
                ctx.idleRetryTicks = BMS_IDLE_RETRY_TICKS;
                break;
            } 
            
            if (!operating_inputs_good(inputs)) {
                ctx.state = BMS_STATE_FAULT;
            } else {
                ctx.state = BMS_STATE_READY;
            }
            break;

        case BMS_STATE_READY:
            if (!operating_inputs_good(inputs)) {
                ctx.state = BMS_STATE_FAULT;
            } else {
                ctx.state = inputs.chargingRequested ?
                    BMS_STATE_CHARGING : BMS_STATE_RUNNING;
            }
            break;

        case BMS_STATE_RUNNING:
            if (!operating_inputs_good(inputs)) {
                ctx.state = BMS_STATE_FAULT;
            } else if (inputs.chargingRequested) {
                enter_idle();
            }
            break;

        case BMS_STATE_CHARGING:
            if (!operating_inputs_good(inputs)) {
                ctx.state = BMS_STATE_FAULT;
            } else if (!inputs.chargingRequested) {
                enter_idle();
            }
            break;

        case BMS_STATE_FAULT:
            if (inputs.resetRequested) {
                enter_idle();
            }
            break;

        default:
            ctx.state = BMS_STATE_FAULT;
            ctx.idleRetryTicks = 0;
            break;
    }

    /* Outputs reflect transitions, including faults, in the same step. */
    outputs.state = ctx.state;
    outputs.shutdownCircuitClosed = ctx.state == BMS_STATE_READY ||
                                    ctx.state == BMS_STATE_RUNNING ||
                                    ctx.state == BMS_STATE_CHARGING;
    outputs.canBalance = ctx.state == BMS_STATE_CHARGING;
}