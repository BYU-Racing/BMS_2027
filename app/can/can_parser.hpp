// Filename:  can_parser.hpp
// Desc:      Header for STM32 CAN parsing
// Author:    Blake Hill

#include "CAN_message_t.h"

struct MotorCanData {
    float dcBusCurrent;
    float dcBusVoltage;

    uint8_t inverterState;
    uint8_t rollingCounter;
    uint8_t vsmState;

    // Inverter Startup Faults
    uint16_t postFaultLow;
    uint16_t postFaultHigh;

    // Inverter runtime faults
    uint16_t runFaultLow;
    uint16_t runFaultHigh;

    // Message timestamps
    uint32_t lastCurrentMs;
    uint32_t lastVoltageMs;
    uint32_t lastStateMs;
    uint32_t lastFaultInfoMs;
};

struct DataCanData {
    float coolantFlow;
    float coolantPressure;
    float coolantTempA;
    float coolantTempB;
    float lvVoltage;

    // Message timestamps
    uint32_t lastCoolantTempMs;
    uint32_t lastCoolantInfoMs;
    uint32_t lastLvSocMs;
};


void parse_motor_can(CAN_message_t& msg, MotorCanData& data, const uint32_t now_ms);

void parse_data_can(CAN_message_t& msg, DataCanData& data, const uint32_t now_ms);