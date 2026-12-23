#include "control.hpp"

static bool connections_ready(const BmsInputs& inputs) {
  return inputs.isoSpiConnected && inputs.canConnected;
}

// Capture every failed check on the shutdown tick.
static bool check_operating_inputs(const BmsInputs& inputs, BmsOutputs& outputs) {
  uint8_t mask = 0;
  if (!connections_ready(inputs)) mask |= 1u << BMSFAULT;
  if (!inputs.modulesPresent || !inputs.tempSensorsPresent || !inputs.voltageSensorsPresent) mask |= 1u << MISSINGDATA;
  if (!inputs.voltagesBelowMax) mask |= 1u << OVERVOLTAGE;
  if (!inputs.voltagesAboveMin) mask |= 1u << UNDERVOLTAGE;
  if (!inputs.tempsBelowMax) mask |= 1u << OVERTEMPERATURE;
  if (!inputs.tempsAboveMin) mask |= 1u << UNDERTEMPERATURE;
  outputs.reasons.reasons = mask;
  return mask == 0;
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

      if (check_operating_inputs(inputs, outputs)) {
        ctx.state = BMS_STATE_READY;
      } else {
        trigger_fault(outputs.reasons);
      }
      break;

    case BMS_STATE_READY:
      if (!check_operating_inputs(inputs, outputs)) {
        trigger_fault(outputs.reasons);
      } else {
        ctx.state = inputs.chargingRequested ? BMS_STATE_CHARGING : BMS_STATE_RUNNING;
      }
      break;

    case BMS_STATE_RUNNING:
      if (!check_operating_inputs(inputs, outputs)) {
        trigger_fault(outputs.reasons);
      } else if (inputs.chargingRequested) {
        enter_idle();
      }
      break;

    case BMS_STATE_CHARGING:
      if (!check_operating_inputs(inputs, outputs)) {
        trigger_fault(outputs.reasons);
      } else if (!inputs.chargingRequested) {
        enter_idle();
      }
      break;

    case BMS_STATE_FAULT:
      if (inputs.resetRequested) {
        outputs.reasons = {};
        enter_idle();
      }
      break;

    default:
      outputs.reasons.reasons = 1u << BMSFAULT;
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
