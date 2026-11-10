#pragma once

#include "include/balance.h"

/* Temporary LTC6811/isoSPI interface */

typedef enum {
    LTC6811_DRIVER_OK,
    LTC6811_DRIVER_ERROR
} Ltc6811DriverStatus;

/*
 * Returns a complete pack snapshot with voltages in mV.
 * Module/cell ordering matches the balance masks.
 */
Ltc6811DriverStatus Ltc6811Driver_ReadPackReadings(PackReadings *readings);

/*
 * Applies the complete selection synchronously; zero bits disable bleeding.
 * Request storage belongs to the caller.
 */
Ltc6811DriverStatus Ltc6811Driver_ApplyBalanceRequest(const BalanceRequest *request);
