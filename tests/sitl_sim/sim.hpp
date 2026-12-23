#pragma once
#include "app_bridge.h"
#include "bms_data.h"
#include "can_buses.h"
#include "control.hpp"
#include "flash.hpp"
#include "pack_constants.h"
#include <ostream>
#include <vector>

// Each scenario owns the simulated board until the next Sim is constructed.
struct Transfer {
    const char* bus;
    const char* direction;
    CAN_message_t message;
};

struct Board {
    bool pa1 = false, online = true, writeProtected = false;
    uint32_t tick = 0;
    unsigned trips = 0, programs = 0, erases = 0;
    std::vector<Transfer> traffic;
    void reset();
};
extern Board board;
extern "C" ShutDownReasons shutdownReasons;
extern bool errorLoggingActive;

enum Devices { Pack = 1, Flash = 2, CAN = 4, Shutdown = 8, All = 15 };

class Sim {
public:
    Sim(std::ostream& trace, int devices);
    int ms = 0;
    PackReadings& pack;
    BmsInputs& inputs;
    BmsOutputs& outputs;
    FlashStorage storage;

    void step();
    void connect(bool online);
    void inject(CanBus& bus, CAN_message_t frame);
    bool receive(CanBus& bus, CAN_message_t& frame);
    bool send(CanBus& bus, CAN_message_t frame);
    bool write(const FlashData& record);
    bool logPack();
    bool restartFlash();
    bool erase(uint32_t sector);

private:
    std::ostream& out;
    int enabled;
    const char* operation = "Init";
    bool ready = false, success = false;
    void writeFlash();
    void writeCAN();
};
