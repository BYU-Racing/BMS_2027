# BMS SITL monitor

(Made with Codex)

Open `index.html` in a desktop browser. Select a **SITL** run to replay native code. **Overview** shows all devices in that run on one timeline. Select a device to focus on it. Click any pack module to inspect its 12 cell voltages and 10 thermistors. Blue cells have their balance bit set.

- **Inject demo fault** creates an illustrative browser-only run. The demo is also available before building the native simulator.
- **Open trace** replays a saved JSONL run. Click an event to jump to its frame.
- **Connect live** in desktop Chrome or Edge follows a file you select. Start the writer first. Flush each complete line and use a fresh file per test. Seeking or stepping stops live updates. Reconnect to resume.
- **Download** saves all loaded frames. The monitor keeps the run in memory.

## Build and run

From the repository root in PowerShell with Visual Studio 2022 C++ Build Tools, run these commands. The first command configures the host build. Repeat the last two after editing a scenario or production code, then refresh the dashboard.

```powershell
cmake -S tests/sitl_sim -B tests/sitl_sim/build/native -G "Visual Studio 17 2022" -A x64
cmake --build tests/sitl_sim/build/native --config Release --parallel
tests/sitl_sim/build/native/Release/sitl.exe
```

The runner rewrites `build/<name>.jsonl` for each selected run. Running all scenarios also generates `build/runs.js` for the dropdown. Build outputs are ignored by Git. For live viewing, run `tests/sitl_sim/build/native/Release/sitl.exe combined --live` and follow `combined.jsonl`. Omit `--live` to run at full speed.

| Run | What to look for |
| --- | --- |
| `combined` | Every 500 ms the scenario stores pack extrema. CAN drops at 2 s, returns at 3 s and the scenario requests a reset at 4 s. Compare the controller request with PA1. |
| `overheating` | M05 T03 reaches 75 �C at 2 s. Checks controller fault and PA1. |
| `flash` | Write protection from 1 to 1.5 s, sector rollover and a new storage instance at 2.5 s recovering data from the same simulated chip. |
| `can` | MotorCAN receives a brake frame. The scenario forwards it to DataCAN. TX queues during a stall and an RX burst overflows the buffer. |
| `can_tx` | Synthetic DataCAN ID `0x7FF` every 100 ms. TX stalls at 500 ms, fills 15 slots, rejects the next send, and drains at 2100 ms. Also checks invalid requests and an empty MotorCAN frame. |
| `multiple_faults` | Four simultaneous failures at 1 s produce one trip, mask 0x2B and active logging. |
| `shutdown` | Overtemperature at 1 s, explicit logging stop and PA1 reinitialization at 2 s, then a direct combined overcurrent-device and missing-data mask (0x30) at 3 s. |

## Write a scenario

Add a function above the scenario list in `scenarios.cpp`. The runner calls it before each `BMS_CONTROL_PERIOD_MS` tick. Changes persist between calls. Check the previous step's outputs or inspect the emitted trace. A failed `check` stops the runner with a nonzero exit code.

```cpp
static void interruptedCharge(Sim& sim) {
    sim.inputs.chargingRequested = true;
    if (sim.ms == 500) sim.connect(false);
    if (sim.ms == 500 + BMS_CONTROL_PERIOD_MS)
        check(sim.outputs.state == BMS_STATE_FAULT && errorLoggingActive && !board.pa1, "Expected trip");
    if (sim.ms == 800) sim.connect(true);
    sim.inputs.resetRequested = sim.ms == 1200;
}
```

Add `{"charge_loss", Pack | CAN | Shutdown, 2000, interruptedCharge},` to the array. The duration is in milliseconds. Rebuild and run all, then select **SITL · charge_loss**. Use any combination of device flags. Pack runs include the shutdown observer.

- **Pack** calls production `validate_inputs` before `control_step`. For M05, use `sim.pack.modules[4].cells[6].voltage_mV = 3700` for 3.7 V on C07 and `sim.pack.modules[4].therms[2].temp_tenth_C = 750` for 75 �C on T03. Set `missingCells |= 1u << 6` or `missingTherms |= 1u << 2` on that module to simulate a missing reading. The GUI shows missing readings as null and flash logging rejects incomplete samples.
- **Flash** calls `FlashStorage` over an in-memory QSPI model with geometry from `flash_config.h`. Use `sim.logPack()` for mV and nonnegative whole °C, `sim.write(record)` for custom `FlashData`, `sim.erase(address)` for a sector, and `sim.restartFlash()` for recovery. The model checks bounds, page boundaries, erase alignment and NOR bit transitions. Each scenario starts erased.
- **CAN** uses `can_buses.c` and `can_bus.c`. Call `sim.inject`, `sim.receive` and `sim.send` on DataCAN or MotorCAN. RX counts frames consumed by the scenario. TX counts frames accepted by simulated hardware. `sim.connect` sets both link availability and the controller input. Forwarding and the loss schedule belong to the scenario.
- **Shutdown** uses `SafetyCircuit.c` and the real app bridge with simulated GPIO. The panel shows the logging flag and last trip. LogErrors is still empty. `TriggerShutdown` drives PA1 low. `SafetyCircuit_Init` drives it high. A controller reset alone does not write PA1. Pin level and software request are observations, not physical contact feedback.

Standard data frames sent with `sim.send` use the firmware's `can_bus_send`. A CAN-enabled scenario can also call it directly.

```cpp
const uint8_t payload[] = {0x34, 0x12};
check(can_bus_send(&DataCAN, 0x7ff, payload, sizeof(payload)), "TX rejected");
```

Success means queued or handed to the simulated peripheral. The model accepts frames immediately when unblocked and does not simulate bus timing or acknowledgments. SITL calls the production CAN write task every 100 ms for DataCAN retries and error logging. Call `can_bus_service(&MotorCAN)` explicitly to retry stalled MotorCAN traffic without another write. Test payloads come from scenarios. Firmware telemetry scheduling is still unfinished.

SITL uses the generated C code in `app/can/generated` to decode StartSwitch and BrakePressure. Other frames display raw bytes. For GCC, configure with `cmake -S tests/sitl_sim -B tests/sitl_sim/build/gcc -G Ninja`, build with `cmake --build tests/sitl_sim/build/gcc`, then run `tests/sitl_sim/build/gcc/sitl.exe`.

## Pack-only C++ example

After building SITL on Windows, run the example from the repository root. This overwrites the specified trace.

```powershell
tests/sitl_sim/build/native/Release/sitl_example.exe tests/sitl_sim/build/example.jsonl
```

Open `build/example.jsonl` in the monitor. The example calls the real controller every 10 ms with synthetic readings and the production shutdown code. M05 loses C07 at 2 s. At 4 s the sample returns. The controller stays in FAULT until the reset at 5 s.

## Trace format

Write one UTF-8 JSON object per line in chronological order. Each run uses a consistent selection of devices. The table lists pack fields. Device-only traces use `t_ms` and one or more of `flash`, `can`, `shutdown`. Use the generated JSONL files as templates.

| Field | Value |
| --- | --- |
| `t_ms`, `state` | Integer milliseconds and IDLE, READY, RUNNING, CHARGING or FAULT |
| `canConnected`, `isoSpiConnected` | Boolean connection flags |
| `shutdownCircuitClosed`, `canBalance` | Boolean controller outputs |
| `modules` | Nine objects, M01 through M09 in electrical order |
| `modules[i].status` | `ok`, `warning`, `fault` or `offline` |
| `mv`, `temp_C` inside each module | 12 integer millivolt readings and 10 Celsius readings. Use `null` for missing values. Offline modules can omit both arrays. |
| Optional `reason`, `channel`, `balanceMask` | Status text, affected C01–C12 or T01–T10, and a 12-bit integer with bit 0 for C01 |

Pack runs use the firmware validator and configured limits. The shutdown panel shows the last mask sent to TriggerShutdown. The trace stores its numeric value in `shutdown.reasonMask` and the decoded names in `shutdown.reason`. Missing readings suppress the affected totals and flag an otherwise healthy module. The shutdown display shows the controller request. Demo fault values are illustrative.
