#include "sim.hpp"
#include "trace.hpp"
#include <algorithm>
#include <iomanip>
#include <stdexcept>
#ifdef SITL_DBC
#include "can_parser.hpp"
#endif

Sim::Sim(std::ostream& trace, int devices) : out(trace), enabled(devices) {
    board.reset();
    out << std::boolalpha;
    if (enabled & Flash) ready = success = storage.init();
    if (enabled & CAN) can_buses_init();
    if (enabled & Pack) enabled |= Shutdown;
    if (enabled & Shutdown) SafetyCircuit_Init();
    inputs.isoSpiConnected = inputs.canConnected = inputs.modulesPresent = true;
    inputs.tempSensorsPresent = inputs.voltageSensorsPresent = true;
    inputs.tempsGood = inputs.voltagesGood = true;
    for (int i = 0; i < NUM_MODULES; ++i) {
        for (auto& cell : pack.modules[i].cells) cell = {3700,true};
        for (int j = 0; j < NUM_THERM_PER_MOD; ++j) temp[i][j] = 25 + (i+j)%6;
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
    for (int i = 0; i < NUM_MODULES; ++i) {
        for (const auto& cell : pack.modules[i].cells) {
            if (!cell.valid) {
                operation = "Invalid sample";
                return success = false;
            }
            data.volt_min = std::min<uint32_t>(data.volt_min,cell.voltage_mV);
            data.volt_max = std::max<uint32_t>(data.volt_max,cell.voltage_mV);
        }
        for (int t : temp[i]) {
            if (t < 0) throw std::domain_error("FlashData needs an unsigned temperature encoding");
            data.temperature_min = std::min<uint32_t>(data.temperature_min,t);
            data.temperature_max = std::max<uint32_t>(data.temperature_max,t);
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
#ifdef SITL_DBC
        static CanParser parser(SITL_DBC);
        static const auto messages = parser.getMessages();
        const auto it = messages.find(m.id);
        if (!m.flags.remote && !m.flags.extended && it != messages.end() && it->second->MessageSize() == m.len) {
            if (auto decoded = parser.parse_frame(m)) {
                out << R"(,"signals":{)";
                bool first = true;
                for (const auto& [key,value] : decoded->getSignals()) {
                    out << (first ? "" : ",") << std::quoted(key) << ':' << value;
                    first = false;
                }
                out << '}';
            }
        }
#endif
        out << '}';
    }
    out << "]}";
    board.traffic.clear();
}

void Sim::step() {
    static const char* reasons[] = {"OVERVOLTAGE","UNDERVOLTAGE","UNDERTEMPERATURE",
        "OVERTEMPERATURE","OVERCURRENTDEVICE","MISSINGDATA","BMSFAULT"};
    if (enabled & Pack) controller.control_step(inputs,outputs);
    if (enabled & CAN) {
        can_bus_service(&DataCAN);
        can_bus_service(&MotorCAN);
    }
    out << R"({"t_ms":)" << ms;
    if (enabled & Pack) writePackFields(out,pack,inputs,outputs,temp);
    if (enabled & Flash) writeFlash();
    if (enabled & CAN) writeCAN();
    if (enabled & Shutdown) {
        out << R"(,"shutdown":{"pa1":)" << board.pa1 << R"(,"trips":)" << board.trips
            << R"(,"wakes":)" << board.wakes << R"(,"reason":)"
            << std::quoted(board.trips ? reasons[shutdownReason] : "") << '}';
    }
    out << "}\n" << std::flush;
    if (!out) throw std::runtime_error("Trace write failed");
    ms += BMS_CONTROL_PERIOD_MS;
}
