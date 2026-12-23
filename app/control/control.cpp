#include "control.hpp"

static bool connections_ready(const BmsInputs& inputs) {
  return inputs.isoSpiConnected && inputs.canConnected;
}

// Returns true if inputs are all good, false if not
static bool check_operating_inputs(const BmsInputs& inputs, BmsOutputs& outputs) {
  if(!connections_ready(inputs)){
    outputs.reasons |= 1u << ShutDownReason::BMSFAULT;
    return false;
  }
  if(!inputs.modulesPresent || !inputs.tempSensorsPresent || !inputs.voltageSensorsPresent){
    outputs.reasons |= 1u << ShutDownReason::MISSINGDATA;
    return false;
  }
  if(!inputs.voltagesBelowMax){
    outputs.reasons |= 1u << ShutDownReason::OVERVOLTAGE;
    return false;
  }
  if(!inputs.voltagesAboveMin){
    outputs.reasons |= 1u << ShutDownReason::UNDERVOLTAGE;
    return false;
  }
  if(!inputs.tempsBelowMax){
    outputs.reasons |= 1u << ShutDownReason::OVERTEMPERATURE;
    return false;
  }
  if(!inputs.tempsAboveMin){
    outputs.reasons |= 1u << ShutDownReason::UNDERTEMPERATURE;
    return false;
  }
  return true;
}

ControlLogic::ControlLogic() : ctx{BMS_STATE_IDLE, 0} {
}

void ControlLogic::enter_idle() {
  ctx.state          = BMS_STATE_IDLE;
  ctx.idleRetryTicks = 0;
}

void ControlLogic::trigger_fault(ShutDownReasons reasons) {
  ctx.state = BMS_STATE_FAULT;
  TriggerShutdown(reasons);
}

void ControlLogic::control_step(const BmsInputs& inputs, BmsOutputs& outputs) {
  // Previous state and output logic, retained for comparison.
  switch (ctx.state) {
    case BMS_STATE_IDLE:
      if (ctx.idleRetryTicks > 0) {
        --ctx.idleRetryTicks;
        if (ctx.idleRetryTicks > 0) {
          break;
        }
      }

      if (!connections_ready(inputs)) {
        ctx.idleRetryTicks = BMS_IDLE_RETRY_TICKS;
        break;
      }

      if (operating_inputs_good(inputs)) {
        ctx.state = BMS_STATE_READY;
      } else {
        trigger_fault(outputs.reasons);
      }
      break;

    case BMS_STATE_READY:
      if (!operating_inputs_good(inputs)) {
        trigger_fault(outputs.reasons);
      } else {
        ctx.state = inputs.chargingRequested ? BMS_STATE_CHARGING : BMS_STATE_RUNNING;
      }
      break;

    case BMS_STATE_RUNNING:
      if (!operating_inputs_good(inputs)) {
        trigger_fault(outputs.reasons);
      } else if (inputs.chargingRequested) {
        enter_idle();
      }
      break;

    case BMS_STATE_CHARGING:
      if (!operating_inputs_good(inputs)) {
        trigger_fault(outputs.reasons);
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
      trigger_fault(outputs.reasons);
      ctx.idleRetryTicks = 0;
      break;
  }

  /* Outputs reflect transitions, including faults, in the same step. */
  outputs.state = ctx.state;
  outputs.shutdownCircuitClosed =
    ctx.state == BMS_STATE_READY || ctx.state == BMS_STATE_RUNNING || ctx.state == BMS_STATE_CHARGING;
  outputs.canBalance = ctx.state == BMS_STATE_CHARGING;
}