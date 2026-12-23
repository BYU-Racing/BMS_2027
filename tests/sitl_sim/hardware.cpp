#include "sim.hpp"
#include "fdcan.h"
#include "flash_qspi.h"
#include "stm32g4xx_hal.h"
#include "cmsis_os2.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

Board board;
extern "C" {
FDCAN_HandleTypeDef hfdcan2, hfdcan3;
osThreadId_t ErrorLoggingTaskHandle = &board;
}
static std::vector<uint8_t> chip;

void Board::reset() {
    *this = {};
    hfdcan2 = hfdcan3 = {};
    chip.assign(EXT_FLASH_CAPACITY_BYTES, 0xff);
    ErrorLoggingTaskHandle = this;
}

// QSPI boundary. The production FlashStorage selects addresses and handles recovery.
static bool inRange(uint32_t addr, uint32_t size) {
    return size && addr < chip.size() && size <= chip.size() - addr;
}

flash_status_t flash_read(uint32_t addr, void* dst, uint32_t size) {
    if (!dst || !inRange(addr,size)) return FLASH_INVALID_ARGUMENT;
    std::memcpy(dst,chip.data()+addr,size);
    return FLASH_OK;
}

flash_status_t flash_erase(uint32_t addr, uint32_t size) {
    if (board.writeProtected) return FLASH_WRITE_PROTECTED;
    if (!inRange(addr,size) || addr % EXT_FLASH_SECTOR_SIZE || size % EXT_FLASH_SECTOR_SIZE)
        return FLASH_INVALID_ADDRESS;
    std::fill_n(chip.data()+addr,size,0xff);
    ++board.erases;
    return FLASH_OK;
}

flash_status_t flash_write(uint32_t addr, const void* src, uint32_t size) {
    if (board.writeProtected) return FLASH_WRITE_PROTECTED;
    if (!src || !inRange(addr,size) || size > EXT_FLASH_PAGE_SIZE - addr % EXT_FLASH_PAGE_SIZE)
        return FLASH_INVALID_ARGUMENT;
    const auto* data = static_cast<const uint8_t*>(src);
    // Reject attempts to set a cleared NOR bit without erasing first.
    for (uint32_t i = 0; i < size; ++i)
        if ((chip[addr+i] & data[i]) != data[i]) return FLASH_ERROR;
    std::memcpy(chip.data()+addr,data,size);
    ++board.programs;
    return FLASH_OK;
}

void HAL_GPIO_WritePin(int port, int pin, int level) {
    if (port != GPIOA || pin != GPIO_PIN_1) std::abort();
    board.pa1 = level == GPIO_PIN_SET;
    if (!board.pa1) ++board.trips;
}

uint32_t osThreadFlagsSet(osThreadId_t thread, uint32_t flags) {
    if (thread == ErrorLoggingTaskHandle && (flags & 1)) ++board.wakes;
    return flags;
}

void Error_Handler() { std::abort(); }
int HAL_FDCAN_ConfigGlobalFilter(FDCAN_HandleTypeDef*, int, int, int, int) { return HAL_OK; }
int HAL_FDCAN_Start(FDCAN_HandleTypeDef*) { return HAL_OK; }
int HAL_FDCAN_ActivateNotification(FDCAN_HandleTypeDef*, int, int) { return HAL_OK; }
int HAL_FDCAN_GetTxFifoFreeLevel(FDCAN_HandleTypeDef* h) { return board.online && !h->blocked; }
int HAL_FDCAN_GetRxFifoFillLevel(FDCAN_HandleTypeDef* h, int) { return h->pending; }

static const char* name(FDCAN_HandleTypeDef* h) { return h == &hfdcan2 ? "DataCAN" : "MotorCAN"; }

int HAL_FDCAN_AddMessageToTxFifoQ(FDCAN_HandleTypeDef* h, FDCAN_TxHeaderTypeDef* tx, const uint8_t* bytes) {
    if (tx->DataLength > 8) return HAL_ERROR;
    CAN_message_t frame{tx->Identifier, {tx->IdType == FDCAN_EXTENDED_ID, tx->TxFrameType == FDCAN_REMOTE_FRAME},
                        static_cast<uint8_t>(tx->DataLength), {}};
    std::copy_n(bytes,frame.len,frame.buf);
    board.traffic.push_back({name(h),"TX",frame});
    ++h->tx;
    return HAL_OK;
}

int HAL_FDCAN_GetRxMessage(FDCAN_HandleTypeDef* h, int, FDCAN_RxHeaderTypeDef* rx, uint8_t* bytes) {
    const auto& frame = h->incoming;
    rx->Identifier = frame.id;
    rx->IdType = frame.flags.extended ? FDCAN_EXTENDED_ID : FDCAN_STANDARD_ID;
    rx->RxFrameType = FDCAN_DATA_FRAME;
    rx->DataLength = frame.len;
    std::copy_n(frame.buf,frame.len,bytes);
    h->pending = false;
    return HAL_OK;
}

static void validate(const CAN_message_t& frame) {
    if (frame.len > 8 || frame.id > (frame.flags.extended ? 0x1fffffffU : 0x7ffU))
        throw std::invalid_argument("Invalid classic CAN frame");
}

void Sim::connect(bool online) { inputs.canConnected = board.online = online; }

void Sim::inject(CanBus& bus, CAN_message_t frame) {
    validate(frame);
    if (!board.online || frame.flags.remote) return; // can_bus_start rejects remote frames
    bus.hfdcan->incoming = frame;
    bus.hfdcan->pending = true;
    HAL_FDCAN_RxFifo0Callback(bus.hfdcan,FDCAN_IT_RX_FIFO0_NEW_MESSAGE);
}

bool Sim::receive(CanBus& bus, CAN_message_t& frame) {
    if (!can_bus_read(&bus,&frame)) return false;
    board.traffic.push_back({name(bus.hfdcan),"RX",frame});
    ++bus.hfdcan->rx;
    return true;
}

bool Sim::send(CanBus& bus, CAN_message_t frame) {
    validate(frame);
    if (!frame.flags.extended && !frame.flags.remote)
        return can_bus_send(&bus, frame.id, frame.buf, frame.len);
    return can_bus_write(&bus,&frame);
}
