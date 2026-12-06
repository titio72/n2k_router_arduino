# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

An NMEA2000 (N2K) gateway for ESP32. Reads marine sensors (GPS, barometer, humidity, engine tachometer, battery monitor via VE.Direct) and publishes data to the N2K CAN bus network. Also exposes sensor data over BLE for configuration and monitoring.

## Build & Flash Commands

```bash
# Build for the current ESP32-S3 board (PCB v3.0, I2C GPS)
pio run -e esp32-s3-3-0

# Flash and monitor
pio run -e esp32-s3-3-0 --target upload
pio device monitor -e esp32-s3-3-0

# Run all unit tests (native/desktop)
pio test -e test

# Run a single test suite
pio test -e test --filter test_tachometer
pio test -e test --filter test_configuration
pio test -e test --filter test_bmv712
pio test -e test --filter test_agents
pio test -e test --filter test_bleconf
pio test -e test --filter test_commands
pio test -e test --filter test_meteo
pio test -e test --filter test_ve_direct
pio test -e test --filter test_deferred
pio test -e test --filter test_reset_button
pio test -e test --filter test_temperature
pio test -e test --filter test_n2k_router
pio test -e test --filter test_stw_calibration
```

Available build environments (see `platformio.ini`):

| Env | Board / GPS |
|-----|-------------|
| `esp32-s3-3-0` | PCB v3.0, I2C GPS (release) |
| `esp32-s3-uart-m10-3-0` | PCB v3.0, UART u-blox M10 GPS, SparkFun GNSS v3 library (release) |
| `esp32-s3-1-0` | PCB v1.0, I2C GPS, OLED display (release) |
| `esp32-s3-gps-uart-2-0` | PCB v2.0, UART GPS, reset button (debug) |
| `esp32-s3-gps-uart-3-0` | PCB v3.0, UART GPS (release) |
| `test` | native/desktop unit tests |

### Crash Debugging

`pio device monitor` decodes ESP32 panic backtraces automatically (`monitor_filters = esp32_exception_decoder` in `platformio.ini`).

## Architecture

### Agent Pattern

Every sensor/service module is an **Agent**: a class implementing the four methods declared by the `AB_AGENT` macro in `src/Agents.hpp`:

```cpp
void setup(Context &ctx);
void enable(Context &ctx);
void disable(Context &ctx);
bool is_enabled();
void loop(unsigned long time_micros, Context &ctx);
```

`main.cpp` drives every agent via the `handle_agent_loop()` template, which handles enable/disable and retry logic: up to `MAX_RETRY=3` quick attempts, then (when the caller passes a `retry_at` timestamp, as `main.cpp` does) one more attempt every `AGENT_RETRY_COOLDOWN_USEC` (30 s). Agents are always passed a `Context` reference. Hardware that is compiled out (`GPS_TYPE=0`, `DO_VE_DIRECT=0`, `DO_TACHOMETER=0`, no `RESET_PIN`) is replaced by a `Dummy` agent (`src/Dummy.h`).

Whether an agent is enabled at runtime is controlled by the `N2KServices` bitfield stored in `Configuration` (e.g. `conf.get_services().is_use_tacho()`). This is separate from the compile-time `DO_TACHOMETER` flag: the compile-time flag controls whether the agent is compiled in; the runtime flag controls whether `handle_agent_loop()` calls `enable()` on it each cycle.

### Context (src/Context.h)

The central dependency-injection struct passed to all agents:

```cpp
struct Context {
    N2KSender& n2k;      // send NMEA2000 messages to CAN bus
    Configuration& conf; // read persistent configuration
    Data& data_cache;    // shared sensor data cache
};
```

Tests use the `MOCK_CONTEXT` macro (defined in `Context.h`) to instantiate `NullN2KSender`, `MockConfiguration`, and a `Data` object.

### EngineHours (src/Conf.h)

`EngineHours` is a separate class from `Configuration` and is **not** part of `Context`. It stores cumulative engine time in milliseconds, persisted in NVS (`Preferences`, namespace `n2krouter`, key `engine_ms`) rather than in the `Conf` EEPROM buffer, so the `Conf` layout can change without moving it; a stored value above 100 000 h is treated as corrupted and read as 0 (desktop/test builds use an in-memory default). The instance is passed directly to `Tachometer` at construction in `main.cpp`. Tests use `MockEngineHours`, which counts `save_engine_hours()` calls and is defined in `Conf.h` behind `#ifdef PIO_UNIT_TESTING`.

### Data Cache (src/Data.h)

`Data` is the shared in-memory cache written by sensor agents and read by `EnvMessenger`. Key fields:

| Field | Written by | Content |
|-------|-----------|---------|
| `gps` | GPSX | GPSData (fix, lat/lon, COG/SOG, satellites, time) |
| `meteo_0` | MeteoBME | pressure, humidity, temperature from BME280 |
| `meteo_1` | MeteoDHT | temperature/humidity from DHT sensor |
| `battery_svc` | BMV712 | service battery voltage/current/SOC/TTG |
| `battery_eng` | BMV712 | engine/starter battery |
| `engine` | Tachometer | RPM, engine time (ms) |
| `water_data` | SpeedThroughWater, WaterTemperature | STW speed, water temperature |

`Data::get_pressure()`, `get_humidity()`, `get_temperature()`, and `get_temperature_el()` use `Configuration::get_*_source()` (returning `MeteoSource` enum: `METEO_BME=0`, `METEO_DHT=1`, `METEO_NONE=2`) to select which meteo sub-struct to read.

### Threading (src/DeferredEvents.h)

Several tasks run at once: the Arduino loop task (all agents), the N2K task (core 0, NMEA2000 stack), the NimBLE host task (BLE callbacks) and `esp_timer` tasks (pulse sampling). **`Configuration`, `EngineHours` and the `Data` cache are only read/written by the loop task**, and all EEPROM/NVS writes happen there. Callbacks on other tasks must not touch them (or log): they only post to `DeferredEvents` (`post_command`, `post_source_claim`, `post_n2k_activity`) and `_loop()` applies them via `process_deferred_*`. BLE commands therefore take effect within one loop iteration (~5 ms), not inside the BLE callback. Note `Log::tracex` (n2k_tools_libs) uses one shared buffer and is not thread-safe, so avoid logging from non-loop tasks in this repo's code.

### Data Flow

1. Sensor agents (GPS, MeteoBME, MeteoDHT, BMV712, Tachometer, etc.) read hardware and write to `ctx.data_cache`.
2. `EnvMessenger` reads from `ctx.data_cache` every 2 seconds and calls `ctx.n2k.send*()` to push environmental PGNs to the N2K bus.
3. GPS and Tachometer send their own N2K messages directly in their `loop()`.

### N2K Sender Hierarchy

- `N2KSender` (pure virtual interface) — defines all `sendXxx()` methods for each PGN
- `N2KSenderAbstract` — implements all PGN encoding, calls `send_it()` for dispatch
- `N2K_router` — concrete implementation; uses a FreeRTOS queue and a task pinned to core 0 for thread-safe CAN transmission
- `NullN2KSender` — test stub that counts calls without touching hardware

### Configuration (src/Conf.h)

Persisted to EEPROM as a versioned `Conf` struct (`CONF_VERSION = 0x07`). A stored version other than the current one resets to defaults, except 0x06, which is migrated in place: same layout, but its sea temp field held a x100 factor, so only that field is reset (to a 0 offset). Feature flags are stored as bitfields in `N2KServices` (serialized as `uint16_t`). All `save_*()` methods write through to EEPROM immediately.

The STW paddle calibration table (`StwCalibration`, `src/StwCalibration.h`: up to `STW_TABLE_MAX_POINTS` = 5 raw-speed -> true-speed points, both in knots) is not part of `Conf`: like the BLE passkey it lives in NVS (namespace `n2krouter`, key `stw_cal`) through `StwCalibrationPersistence`, and is only touched by the loop task. `Configuration::get_stw_speed(hz)` is the single Hz -> knots conversion used by `SpeedThroughWater`. It first computes the raw speed `hz / STW_DEFAULT_HZ_PER_KN` (4.8 Hz = 1 kn); with the `use_stw_table` service (bit 11) on it returns `table.speed(raw)` (piecewise linear from an implicit (0,0) point, last slope extrapolated above the top point, empty table = identity), ignoring the `s` adjustment factor; with it off it returns `raw * adjustment`. Table points are `raw_kn -> kn`, both in (0, 50]; the NVS blob is version 2 (a version 1 blob, which held Hz -> kn points, reads as an empty table).

`Configuration` and `EngineHours` accept an optional `*Persistence` pointer, defaulting to the real EEPROM implementation. For tests, `MockConfiguration` / `MockEngineHours` are defined inside `#ifdef PIO_UNIT_TESTING` blocks in `Conf.h`.

### Compile-time Feature Flags

Hardware features are selected via preprocessor defines set per environment in `platformio.ini`:

| Flag | Values | Effect |
|------|--------|--------|
| `GPS_TYPE` | 0/1/2 | Dummy / I2C u-blox / UART u-blox |
| `DO_TACHOMETER` | 0/1 | Engine RPM via alternator signal |
| `DO_VE_DIRECT` | 0/1 | Victron BMV712 battery monitor |
| `DO_DISPLAY` | 0/1 | SSD1306 OLED |
| `DO_LOGGER` | 0/1 (default 1) | Serial logging compiled in; the `use_logger` service flag switches it on/off at runtime (also applied at boot: a stored "off" silences the device until re-enabled with the `S` command) |
| `GPS_UBLOX_LIB` | 2 (default) / 3 | SparkFun u-blox GNSS v2 library (legacy UBX-CFG, M8) / v3 library (CFG-VALSET, M10). The two libraries clash, so the GNSS lib is not in `[env].lib_deps`: each env adds `${common.gnss_v2}` or `${common.gnss_v3}` |
| `RESET_PIN` | GPIO / -1 (default) | Push button to GND, hold `RESET_HOLD_USEC` (2 s) to reboot (`ResetButton`) |
| `WATER_TEMP_REF_VOLTAGE` | volts (default 3.3) | Rail feeding the sea-temp NTC (NTC rail -> ADC pin, 10k ADC pin -> GND): 3.3 on PCB v3.0/v4.0, 5.0 on v2.0 |
| `NATIVE` | defined | Desktop build (suppresses Arduino/ESP32 headers) |

All pin assignments (`CAN_TX_PIN`, `ENGINE_RPM_PIN`, `DHT_PIN`, etc.) are also defines, never hardcoded in source.

### BLE Configuration Interface

`BLEConf` exposes the device over BLE. The companion app writes single-character commands dispatched to `CommandHandler::on_command()`:

| Cmd | Meaning |
|-----|---------|
| `S` | Set enabled services bitmask |
| `N` | Set device name |
| `B` | Set battery capacity (Ah) |
| `H` | Set engine hours (seconds) |
| `T` | Tachometer calibration (set actual RPM) |
| `t` | Tachometer adjustment factor (×100) |
| `s` | STW paddle adjustment factor (×100) |
| `a` | STW paddle alpha filter (×100) |
| `w` | Sea temp offset in °C, signed hundredths (e.g. `w-85` = -0.85 °C), -1000..1000; added to the NTC reading (NTC/resistor/rail tolerances shift it by a near-constant amount, so it is an offset, not a factor) |
| `x` | Sea temp alpha filter (×100) |
| `h` | Heartbeat (no-op, resets BLE inactivity timer) |
| `P` | Change BLE pairing passkey (6 digits, 100000-999999) |
| `U` | Add/replace an STW calibration table point, payload `raw_kn,kn` (e.g. `U1.0,0.9`: raw speed 1.0 kn is really 0.9 kn); rejected if the table is full or the calibrated speed would not stay strictly increasing with the raw speed |
| `D` | Delete the STW table point at a raw speed, payload `raw_kn` |
| `Z` | Clear the STW calibration table |

The STW table only affects speed when the `use_stw_table` service flag (bit 11 of the `S` bitmask, services string is 12 chars) is on; flag off keeps the old `s` factor behaviour. Table edits are saved to NVS immediately and take effect within one loop iteration.

The BLE `data` blob is layout version 14 (`BUFFER_LAYOUT_VERSION`), 114 bytes. Since version 14 the 4 bytes at `BUFFER_OFFSET_SEA_TEMP_OFFSET` (70) are the sea temp offset as a signed `int32`, °C x100 (up to 13 they were the unsigned x100 factor). The STW table follows the existing fields as a count byte at `BUFFER_OFFSET_STW_TABLE_COUNT` (93) and then always 5 fixed slots at `BUFFER_OFFSET_STW_TABLE` (94..113), each `uint16 raw100, uint16 kn100` (raw speed and calibrated speed in knots x100); slots past the count are zero, so the layout never changes with the number of points.

Pairing: every device ships with the same factory-default passkey, `BLE_PASSKEY_FACTORY_DEFAULT` (666666) in `src/Conf.h` - Victron-style, the app should prompt the user to change it (`P` command) the first time they connect. The passkey is persisted in NVS (`Configuration::save_ble_passkey()`/`get_ble_passkey()`); `Configuration::is_ble_passkey_default()` tells the app whether it's still the factory value, surfaced as a flag byte in the BLE data blob (`BUFFER_OFFSET_BLE_PASSKEY_DEFAULT`) so the UI can prompt for a change. A `P` command takes effect immediately, without a reboot (`BLEConf::loop()` pushes passkey changes to the BLE stack via `BTInterface::change_passkey()`); already-paired phones are unaffected since the passkey only matters during initial pairing. 0 means no passkey (BLE writes open, native/test builds only). Writing to the `conf`/`command` characteristics requires an encrypted, MITM-authenticated (passkey) link; reads stay open. Heartbeats go to a separate `heartbeat` characteristic (`BLE_HEARTBEAT_UUID`) that is writable without pairing and only resets the inactivity timer (`h` on `command` still works for paired clients). Any number of clients can pair (`CONFIG_BT_NIMBLE_MAX_BONDS=10`).

BLE auto-suspends after `BLE_INACTIVITY_TIMEOUT` (30 s) with no activity.

## Testing Conventions

- Framework: Unity (`#include <unity.h>`)
- Test suites live in `test/test_<name>/`; each has its own `main.cpp` calling `UNITY_BEGIN()` / `UNITY_END()`
- Use `MOCK_CONTEXT` to get a fully wired `Context` without hardware
- Mock objects track call counts (e.g. `MockEngineHours::save_engine_hours_calls`) for assertion
- The `test` environment defines `NATIVE`, `DISABLE_LEDS`, and `PIO_UNIT_TESTING`

## Key External Dependencies (from n2k_tools_libs)

The shared library at `https://github.com/titio72/n2k_tools_libs.git` provides headers used throughout:

- `Log.h` — `Log::tracex(tag, label, format, ...)` for structured serial logging
- `Utils.h` — `check_elapsed(now, &t0, period)` for non-blocking timers
- `N2K.h` — thin wrapper around `ttlappalainen/NMEA2000`
- `BTInterface.h` / `ByteBuffer` — BLE abstraction
- `SpeedSensor.h` / `SpeedSensorInterrupt.h` — pulse counting for tachometer
- `Ports.h` / `ArduinoPort.hpp` — serial port abstraction used by VE.Direct
