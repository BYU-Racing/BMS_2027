// Filename:  can_parser.cpp
// Desc:      STM32 CAN parsing
// Author:    Blake Hill

#include "can_parser.hpp"
#include "byu_racing_can.h"
#include <cmath>

void parse_motor_can(CAN_message_t& msg, MotorCanData& data, const uint32_t now_ms) {
  if (msg.flags.remote || msg.flags.extended) return;

  switch (msg.id) {
    case BYU_RACING_CAN_CURRENT_INFO_FRAME_ID: {
      byu_racing_can_current_info_t curInfo;

      if (msg.len != BYU_RACING_CAN_CURRENT_INFO_LENGTH) {
        return;
      }

      if (byu_racing_can_current_info_unpack(&curInfo, msg.buf, msg.len) != 0) {
        return;
      }

      const float current = byu_racing_can_current_info_dc_bus_current_decode(curInfo.dc_bus_current);
      if (!std::isfinite(current)) return;

      data.dcBusCurrent  = current;
      data.lastCurrentMs = now_ms;
      break;
    }

    case BYU_RACING_CAN_VOLTAGE_INFO_FRAME_ID: {
      byu_racing_can_voltage_info_t voltInfo;

      if (msg.len != BYU_RACING_CAN_VOLTAGE_INFO_LENGTH) {
        return;
      }

      if (byu_racing_can_voltage_info_unpack(&voltInfo, msg.buf, msg.len) != 0) {
        return;
      }

      const float voltage = byu_racing_can_voltage_info_dc_bus_voltage_decode(voltInfo.dc_bus_voltage);
      if (!std::isfinite(voltage)) return;

      data.dcBusVoltage  = voltage;
      data.lastVoltageMs = now_ms;
      break;
    }

    case BYU_RACING_CAN_INTERNAL_STATES_FRAME_ID:
      byu_racing_can_internal_states_t states;

      if (msg.len != BYU_RACING_CAN_INTERNAL_STATES_LENGTH) {
        return;
      }

      if (byu_racing_can_internal_states_unpack(&states, msg.buf, msg.len) != 0) {
        return;
      }

      data.inverterState = byu_racing_can_internal_states_inverter_state_decode(states.inverter_state);
      data.rollingCounter =
        byu_racing_can_internal_states_inverter_rolling_counter_decode(states.inverter_rolling_counter);
      data.vsmState    = byu_racing_can_internal_states_vsm_state_decode(states.vsm_state);
      data.lastStateMs = now_ms;
      break;

    case BYU_RACING_CAN_FAULT_CODES_FRAME_ID:
      byu_racing_can_fault_codes_t codes;

      if (msg.len != BYU_RACING_CAN_FAULT_CODES_LENGTH) {
        return;
      }

      if (byu_racing_can_fault_codes_unpack(&codes, msg.buf, msg.len) != 0) {
        return;
      }

      data.postFaultLow    = byu_racing_can_fault_codes_post_fault_low_decode(codes.post_fault_low);
      data.postFaultHigh   = byu_racing_can_fault_codes_post_fault_high_decode(codes.post_fault_high);
      data.runFaultLow     = byu_racing_can_fault_codes_run_fault_low_decode(codes.run_fault_low);
      data.runFaultHigh    = byu_racing_can_fault_codes_run_fault_high_decode(codes.run_fault_high);
      data.lastFaultInfoMs = now_ms;
      break;
  }
}

void parse_data_can(CAN_message_t& msg, DataCanData& data, const uint32_t now_ms) {
  if (msg.flags.remote || msg.flags.extended) return;

  switch (msg.id) {
    case BYU_RACING_CAN_COOLANT_INFO_FRAME_ID: {
      byu_racing_can_coolant_info_t info;
      if (msg.len != BYU_RACING_CAN_COOLANT_INFO_LENGTH
          || byu_racing_can_coolant_info_unpack(&info, msg.buf, msg.len) != 0 || !std::isfinite(info.coolant_flow)
          || !std::isfinite(info.coolant_pres))
        return;

      data.coolantFlow       = byu_racing_can_coolant_info_coolant_flow_decode(info.coolant_flow);
      data.coolantPressure   = byu_racing_can_coolant_info_coolant_pres_decode(info.coolant_pres);
      data.lastCoolantInfoMs = now_ms;
      break;
    }

    case BYU_RACING_CAN_COOLANT_TEMP_FRAME_ID: {
      byu_racing_can_coolant_temp_t temp;
      if (msg.len != BYU_RACING_CAN_COOLANT_TEMP_LENGTH
          || byu_racing_can_coolant_temp_unpack(&temp, msg.buf, msg.len) != 0 || !std::isfinite(temp.coolant_temp_a)
          || !std::isfinite(temp.coolant_temp_b))
        return;

      data.coolantTempA      = byu_racing_can_coolant_temp_coolant_temp_a_decode(temp.coolant_temp_a);
      data.coolantTempB      = byu_racing_can_coolant_temp_coolant_temp_b_decode(temp.coolant_temp_b);
      data.lastCoolantTempMs = now_ms;
      break;
    }

    case BYU_RACING_CAN_LVSOC_FRAME_ID: {
      byu_racing_can_lvsoc_t lv;
      if (msg.len != BYU_RACING_CAN_LVSOC_LENGTH || byu_racing_can_lvsoc_unpack(&lv, msg.buf, msg.len) != 0
          || !std::isfinite(lv.voltage_charge))
        return;

      data.lvVoltage   = byu_racing_can_lvsoc_voltage_charge_decode(lv.voltage_charge);
      data.lastLvSocMs = now_ms;
      break;
    }
  }
}
