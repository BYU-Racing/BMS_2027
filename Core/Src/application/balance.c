#include "include/balance.h"
#include "include/ltc6811_driver.h"

#include <stddef.h>

void Balance_ComputeRequest(const BmsOutputs *outputs,
                            const PackReadings *pack,
                            uint16_t minCellDelta_mV,
                            BalanceRequest *request) {
    if (request == NULL) {
        return;
    }

    /* Each calculation starts with all bleeding off. */
    for (int module = 0; module < BMS_MODULE_COUNT; module++) {
        request->cellMask[module] = 0u;
    }

    /* The FSM supplies permission through canBalance. */
    if (outputs == NULL || pack == NULL || minCellDelta_mV == 0u ||
        !outputs->canBalance) {
        return;
    }

    /* One reference voltage across the entire pack. */
    uint16_t packMinimum_mV = UINT16_MAX;
    for (int module = 0; module < BMS_MODULE_COUNT; module++) {
        for (int cell = 0; cell < BMS_CELLS_PER_MODULE; cell++) {
            const uint16_t voltage_mV = pack->modules[module].cells[cell].voltage_mV;
            if (voltage_mV < packMinimum_mV) {
                packMinimum_mV = voltage_mV;
            }
        }
    }

    for (int module = 0; module < BMS_MODULE_COUNT; module++) {
        for (int cell = 0; cell < BMS_CELLS_PER_MODULE; cell++) {
            const uint16_t voltage_mV = pack->modules[module].cells[cell].voltage_mV;
            const uint32_t difference_mV = (uint32_t)voltage_mV - packMinimum_mV;

            if (difference_mV >= minCellDelta_mV) {
                request->cellMask[module] |= (uint16_t)(1u << cell);
            }
        }
    }
}

bool Balance_Step(const BmsOutputs *outputs, uint16_t minCellDelta_mV) {
    BalanceRequest request = { 0 };
    if (outputs == NULL || !outputs->canBalance) {
        return Ltc6811Driver_ApplyBalanceRequest(&request) == LTC6811_DRIVER_OK;
    }

    PackReadings pack = { 0 };
    const Ltc6811DriverStatus readStatus =
        Ltc6811Driver_ReadPackReadings(&pack);

    if (readStatus == LTC6811_DRIVER_ERROR) {
        /* The zero request attempts to stop any active bleeding. */
        (void)Ltc6811Driver_ApplyBalanceRequest(&request);
        return false;
    }

    Balance_ComputeRequest(outputs, &pack, minCellDelta_mV, &request);

    const Ltc6811DriverStatus applyStatus =
        Ltc6811Driver_ApplyBalanceRequest(&request);
    return readStatus == LTC6811_DRIVER_OK &&
           applyStatus == LTC6811_DRIVER_OK;
}
