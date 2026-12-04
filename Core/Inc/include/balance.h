#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "include/bms_data.h"
#include "include/control.h"

/*
 * Per-module bleed masks: bits 0..11 map to cells 1..12; upper bits are zero.
 * Each mask replaces the previous selection. A zero mask means all cells off.
 */
typedef struct {
    uint16_t cellMask[BMS_MODULE_COUNT];
} BalanceRequest;

/*
 * Selects cells at least minCellDelta_mV above the pack minimum when the FSM's
 * canBalance flag is true. A zero delta or denied permission leaves masks clear.
 */
void Balance_ComputeRequest(const BmsOutputs *outputs,
                            const PackReadings *pack,
                            uint16_t minCellDelta_mV,
                            BalanceRequest *request);

/*
 * Without FSM permission, sends an all-off request immediately. Otherwise reads
 * the pack and applies the computed masks. Returns true if all driver calls succeed.
 */
bool Balance_Step(const BmsOutputs *outputs, uint16_t minCellDelta_mV);
