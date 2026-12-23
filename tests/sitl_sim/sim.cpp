#include "sim.hpp"
#include "trace.hpp"
#include <algorithm>
#include <iomanip>
#include <iterator>
#include <string>
#include <stdexcept>
#include "byu_racing_can.h"

// Bind scenario inputs to the same objects used by the firmware tasks.
extern PackReadings packData;
extern BmsInputs inputs;
extern BmsOutputs outputs;

Sim::Sim(std::ostream& trace, int devices)
    : pack(packData), inputs(::inputs), outputs(::outputs), out(trace), enabled(devices) {
    board.reset();
    app_init();
    pack = {};
    inputs = {};
    outputs = {};
    out << std::boolalpha;
    if (enabled & Flash) ready = success = storage.init();
    if (enabled & Pack) enabled |= Shutdown;
    if (enabled & (CAN | Shutdown)) can_buses_init();
    if (enabled & Shutdown) SafetyCircuit_Init();
    inputs.isoSpiConnected = inputs.canConnected = inputs.modulesPresent = true;
    for (int i = 0; i < NUM_MODULES; ++i) {
        for (auto& cell : pack.modules[i].cells) cell.voltage_mV = 3700;
        for (int j = 0; j < NUM_THERM_PER_MODULE; ++j)
            pack.modules[i].therms[j].temp_tenth_C = (25 + (i+j)%6) * 10;
    }
}

bool Sim::restartFlash() {
    operation = "Restart";
    storage = FlashStorage{};
    ready = success = storage.init();
    return success;
}

bool Sim::erase(uint32_t sector) {
    operation = "Erase";
    return success = storage.erase_sector(sector);
}

bool Sim::write(const FlashData& record) {
    operation = "Write";
    return success = ready && storage.write_next_data(record);
}

bool Sim::logPack() {
    FlashData data{};
    data.timestamp = ms;
    data.volt_min = data.temperature_min = UINT32_MAX;
    for (const auto& module : pack.modules) {
        if (module.missingCells || module.missingTherms) {
            operation = "Invalid sample";
            return success = false;
        }
        for (const auto& cell : module.cells) {
            data.volt_min = std::min<uint32_t>(data.volt_min, cell.voltage_mV);
            data.volt_max = std::max<uint32_t>(data.volt_max, cell.voltage_mV);
        }
        for (const auto& temp : module.therms) {
            if (temp.temp_tenth_C < 0) {
                operation = "Negative temperature unsupported";
                return success = false;
            }
            const uint32_t t = temp.temp_tenth_C / 10;
            data.temperature_min = std::min(data.temperature_min, t);
            data.temperature_max = std::max(data.temperature_max, t);
        }
    }
    return write(data);
}

void Sim::writeFlash() {
    const auto entry = storage.read_cur_addr_entry();
    const auto data = storage.read_cur_data();
    out << R"(,"flash":{"operation":)" << std::quoted(operation)
        << R"(,"ok":)" << success << R"(,"protected":)" << board.writeProtected
        << R"(,"address":)" << storage.get_current_addr()
        << R"(,"first":)" << storage.get_session_first_addr()
        << R"(,"capacity":)" << EXT_FLASH_CAPACITY_BYTES
        << R"(,"sector":)" << EXT_FLASH_SECTOR_SIZE << R"(,"page":)" << EXT_FLASH_PAGE_SIZE
        << R"(,"programs":)" << board.programs << R"(,"erases":)" << board.erases;
    if (ready && entry && data && entry->lastWrittenAddr == storage.get_current_addr() &&
        data->timestamp != UINT32_MAX) {
        out << R"(,"record":{"ms":)" << data->timestamp
            << R"(,"min_mV":)" << data->volt_min << R"(,"max_mV":)" << data->volt_max
            << R"(,"min_C":)" << data->temperature_min << R"(,"max_C":)" << data->temperature_max
            << R"(,"current":)" << data->current_max << R"(,"other":)" << data->other << "}";
    }
    out << '}';
    operation = "";
}

void Sim::writeCAN() {
    out << R"(,"can":{"online":)" << board.online << R"(,"buses":[)";
    for (const auto* bus : {&DataCAN,&MotorCAN}) {
        const auto& h = *bus->hfdcan;
        if (bus == &MotorCAN) out << ',';
        out << R"({"rx":)" << h.rx << R"(,"tx":)" << h.tx << R"(,"overflow":)" << bus->rx_overflow
            << R"(,"queued":)" << ((bus->tx_head - bus->tx_tail) & (CAN_TX_SIZE-1))
            << R"(,"blocked":)" << h.blocked
            << R"(,"full":)" << (((bus->tx_head + 1) & (CAN_TX_SIZE-1)) == bus->tx_tail)
            << R"(,"pending":)" << ((bus->rx_head - bus->rx_tail) & (CAN_RX_SIZE-1)) << '}';
    }
    out << R"(],"frames":[)";
    for (const auto& transfer : board.traffic) {
        if (&transfer != &board.traffic.front()) out << ',';
        const auto& m = transfer.message;
        out << R"({"bus":)" << std::quoted(transfer.bus) << R"(,"dir":)" << std::quoted(transfer.direction)
            << R"(,"id":)" << m.id << R"(,"extended":)" << m.flags.extended
            << R"(,"remote":)" << m.flags.remote << R"(,"bytes":[)";
        for (unsigned i = 0; i < m.len; ++i) out << (i ? "," : "") << unsigned(m.buf[i]);
        out << ']';
        if (!m.flags.remote && !m.flags.extended) {
            byu_racing_can_brake_pressure_t brake{};
            byu_racing_can_start_switch_t start{};
            if (m.id == BYU_RACING_CAN_BRAKE_PRESSURE_FRAME_ID && m.len == BYU_RACING_CAN_BRAKE_PRESSURE_LENGTH &&
                !byu_racing_can_brake_pressure_unpack(&brake, m.buf, m.len))
                out << R"(,"signals":{"Brake":)" << byu_racing_can_brake_pressure_brake_decode(brake.brake) << '}';
            if (m.id == BYU_RACING_CAN_START_SWITCH_FRAME_ID && m.len == BYU_RACING_CAN_START_SWITCH_LENGTH &&
                !byu_racing_can_start_switch_unpack(&start, m.buf, m.len))
                out << R"(,"signals":{"StartSwitch":)" << byu_racing_can_start_switch_start_switch_decode(start.start_switch) << '}';
        }
        out << '}';
    }
    out << "]}";
    board.traffic.clear();
}

void Sim::step() {
    static const char* reasons[] = {"OVERVOLTAGE","UNDERVOLTAGE","UNDERTEMPERATURE",
        "OVERTEMPERATURE","OVERCURRENTDEVICE","MISSINGDATA","BMSFAULT"};
    if (enabled & Pack) app_ControlTask();
    if ((enabled & (CAN | Shutdown)) && ms % 100 == 0) app_WriteCANLines();
    out << R"({"t_ms":)" << ms;
    if (enabled & Pack) writePackFields(out,pack,inputs,outputs);
    if (enabled & Flash) writeFlash();
    if (enabled & CAN) writeCAN();
    if (enabled & Shutdown) {
        const unsigned mask = shutdownReasons.reasons;
        std::string names;
        for (unsigned i = 0; i < std::size(reasons); ++i) {
            if (!(mask & (1u << i))) continue;
            if (!names.empty()) names += ", ";
            names += reasons[i];
        }
        out << R"(,"shutdown":{"pa1":)" << board.pa1 << R"(,"trips":)" << board.trips
            << R"(,"loggingActive":)" << errorLoggingActive << R"(,"reasonMask":)" << mask
            << R"(,"reason":)" << std::quoted(names) << '}';
    }
    out << "}\n" << std::flush;
    if (!out) throw std::runtime_error("Trace write failed");
    ms += BMS_CONTROL_PERIOD_MS;
    board.tick = ms;
}
