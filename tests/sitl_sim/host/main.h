#pragma once
#include <stdint.h>
#include "CAN_message_t.h"

#define PRINTF(...) ((void)0)
enum {
    HAL_OK, HAL_ERROR,
    FDCAN_ACCEPT_IN_RX_FIFO0 = 0, FDCAN_REJECT_REMOTE = 1,
    FDCAN_IT_RX_FIFO0_NEW_MESSAGE = 1, FDCAN_RX_FIFO0 = 0x40,
    FDCAN_STANDARD_ID = 0, FDCAN_EXTENDED_ID = 0x40000000,
    FDCAN_DATA_FRAME = 0, FDCAN_REMOTE_FRAME = 0x20000000,
    FDCAN_ESI_ACTIVE = 0, FDCAN_BRS_OFF = 0, FDCAN_CLASSIC_CAN = 0, FDCAN_NO_TX_EVENTS = 0
};

typedef struct {
    CAN_message_t incoming;
    bool pending, blocked;
    unsigned rx, tx;
} FDCAN_HandleTypeDef;

typedef struct {
    uint32_t Identifier, IdType, DataLength, TxFrameType, RxFrameType;
    uint32_t ErrorStateIndicator, BitRateSwitch, FDFormat, TxEventFifoControl, MessageMarker;
} FDCAN_TxHeaderTypeDef;
typedef FDCAN_TxHeaderTypeDef FDCAN_RxHeaderTypeDef;

#ifdef __cplusplus
extern "C" {
#endif
void Error_Handler(void);
uint32_t HAL_GetTick(void);
int HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef*, int, int, int, int);
int HAL_FDCAN_Start(FDCAN_HandleTypeDef*);
int HAL_FDCAN_ActivateNotification(FDCAN_HandleTypeDef*, int, int);
int HAL_FDCAN_GetTxFifoFreeLevel(FDCAN_HandleTypeDef*);
int HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef*, FDCAN_TxHeaderTypeDef*, const uint8_t*);
int HAL_FDCAN_GetRxFifoFillLevel(FDCAN_HandleTypeDef*, int);
int HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef*, int, FDCAN_RxHeaderTypeDef*, uint8_t*);
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef*, uint32_t);
#ifdef __cplusplus
}
#endif
