# CPS Node V1 Software Development

**ESP32-S3 Firmware, Embedded HTTP/JSON Communication Stack, Telemetry, Safety, and Browser Control**

This private repository contains the production PlatformIO/Arduino firmware and software-engineering documentation for CPS Node V1. It covers ESP32-S3 sensor acquisition, centralized safety state, radar and directional-head control, AP+STA networking, HTTP/JSON communication, telemetry generation, command handling and acknowledgement, the embedded browser dashboard, TFT presentation, and supporting architecture and audit documentation.

This project is a bidirectional wireless digital telemetry and command communication system built around an ESP32-S3 N16R8. It acquires physical information from a DHT22, MQ-2, flame sensor, and directional HC-SR04; packages that information as structured application-layer telemetry; serves it across Wi-Fi to an offline browser dashboard; and accepts reverse-channel commands for an SG90-mounted ultrasonic observation head.

The communication subsystem is a central project contribution. The firmware does not claim to implement Wi-Fi modulation, coding, BER measurement, RF packet-loss measurement, or SNR measurement. Those responsibilities belong to lower wireless layers. The firmware measures application-layer sequence, freshness, service count, command acknowledgement, HTTP errors, Command Accept RTT, node apply latency, Command Applied RTT, Wi-Fi RSSI/channel, and AP/STA state.

The authoritative physical baseline is [FINAL_HARDWARE_VALIDATION.md](FINAL_HARDWARE_VALIDATION.md). It overrides older migration notes and source comments.

## Companion Physical Development Repository

The public [CPS Node V1 Physical Development repository](https://github.com/hhh-habib/CPS-Node-V1-Physical-Development) contains the prototype photographs, circuit and power documentation, communication and system diagrams, dashboard evidence, bill of materials and cost, and functional validation evidence. This software repository links to that physical record rather than duplicating it.

## Hardware

- ESP32-S3 N16R8: 16 MB flash, 8 MB OPI PSRAM, dual-core 240 MHz, Wi-Fi/BLE
- DHT22 temperature/humidity sensor
- MQ-2 analog gas/smoke sensor (raw ADC only; no ppm claim)
- Active-low digital flame sensor
- HC-SR04 through the validated echo voltage divider
- SG90 with verified 700/1500/2300 us left/front/right calibration
- ST7735S 128x160 TFT, `INITR_BLACKTAB`, rotation 3

### GPIO summary

| GPIO | Function |
|---:|---|
| 4 | MQ-2 analog output through divider |
| 5 | DHT22 data |
| 6 | Flame sensor digital output |
| 8 | ST7735S reset |
| 9 | ST7735S D/C |
| 10 | ST7735S chip select |
| 11 | ST7735S MOSI |
| 12 | ST7735S SCK |
| 14 | HC-SR04 trigger |
| 15 | HC-SR04 echo through divider |
| 16 | SG90 signal |

GPIO 1/2, 7, 13, 17-21, 35-37, and other expansion pins remain reserved as defined by the hardware-validation document.

## Firmware architecture

- `NodeConfig`: node identity, timing, calibration, safety thresholds, and Wi-Fi constants.
- `PinConfig`: the frozen ESP32-S3 GPIO map.
- `SensorManager`: scheduled DHT22, filtered MQ-2 raw ADC, flame acquisition, validity, and freshness.
- `ServoScanner`: validated 50 Hz, 14-bit hardware LEDC servo waveform with calibrated pulse mapping and explicit readiness state.
- `RadarManager`: smooth sweep state machine, interrupt-assisted non-blocking HC-SR04 capture, manual positioning, and recent detections.
- `SafetyManager`: single source of truth for flame, high-gas, and high-temperature alarms.
- `NetworkManager`: persistent NVS credentials, always-on Soft AP, STA reconnection, scanning, RSSI/channel, and mDNS.
- `TelemetryManager`: sequenced compact JSON telemetry and freshness/system/link fields.
- `CommunicationManager`: lightweight HTTP API, command queue/ACK, counters, and error accounting.
- `WebDashboard` / `WebDashboardAssets`: self-contained offline single-page receiver/control UI.
- `DisplayManager`: local ST7735S UI with cached partial redraws and alarm override.
- `main.cpp`: cooperative scheduling and module orchestration only.

No motor, drivetrain, navigation, obstacle-avoidance, IR obstacle, or robot movement logic remains. HC-SR04 data is observation-only and never enters alarm evaluation.

## Scheduling and responsiveness

The main loop is cooperative and has no multi-second operation. DHT22 reads occur every 2.5 s, fast environmental inputs every 100 ms, telemetry frames every 250 ms, TFT updates every 400 ms, and the radar servo steps by 1 degree every 25 ms. Each HC-SR04 measurement generates its LOW/HIGH/LOW trigger waveform directly with deterministic 3 us and 10 us delays (about 13 us total); echo capture and timeout remain interrupt-assisted and non-blocking. The firmware does not call `pulseIn()`.

The SG90 receives a continuous hardware-timed 50 Hz waveform. Logical 0/90/180 degrees map to the verified 700/1500/2300 us pulse widths. Continuous mode samples approximately every four degrees while respecting a 70 ms minimum ultrasonic interval. If LEDC initialization or frequency validation fails, movement remains stationary, movement commands are rejected, and telemetry reports `servo_ready: false`.

## Networking workflow

1. Power the node.
2. Connect a phone/laptop to SSID `node_v1` using password `piku1234`.
3. Open `http://192.168.4.1/` (the dashboard also displays the actual AP IP).
4. On **System**, scan networks, select/enter the home SSID and password, then connect.
5. Credentials are stored in Preferences/NVS under the node-specific namespace and are never returned to the browser.
6. Soft AP remains active in `WIFI_AP_STA` mode while STA is connecting or connected.
7. Use `http://<STA-IP>/` or, when mDNS starts successfully, `http://node-v1.local/`.

**Disconnect** stops STA auto-reconnect until a new connect request or reboot. **Forget** also removes the saved credentials. Unexpected link loss triggers periodic STA recovery while the recovery AP remains available.

> **Prototype access credential:** `node_v1` / `piku1234` is the validated default SoftAP credential for this prototype baseline. Change it before operating the node in an untrusted or exposed environment. Home/STA credentials are stored in device NVS and must not be committed to source control.

## Dashboard

- **Overview**: concise environment, radar, alarm, uptime, RSSI, sequence, and bidirectional path summary.
- **Environment**: validity/freshness, thresholds, MQ-2 raw/filtered values, temperature, humidity, and flame.
- **Radar**: 150 cm semicircle, 50/100/150 cm rings, current beam, recent fading measurements, mode controls, and manual left/front/right/scan commands.
- **System**: node memory/build data, AP/STA details, Wi-Fi provisioning, copyable addresses, application-layer metrics, and a 10-sample ping link test.

The sticky red alarm banner is driven only by server-provided `SafetyManager` state. Browser sound uses Web Audio, requires user activation, and can be muted without hiding visual warnings.

## Radar modes

**Continuous:** smooth left-to-right and right-to-left motion across logical 0-180 degrees. Telemetry distinguishes `angle` (the current moving beam/servo angle) from `sample_angle` (the angle associated with the latest completed distance). Valid 2-150 cm measurements are stored in a 40-entry ring and exposed for 3.5 seconds. The dashboard plots those recent measurements by polar geometry. They are not object identities or tracks.

**Manual:** switching mode immediately stops continuous sweep. `LOOK_LEFT`, `LOOK_FRONT`, and `LOOK_RIGHT` move to the calibrated positions, wait 250 ms for mechanical settling, and then measure. `RADAR_SCAN` measures at the current manual angle.

## Alarm thresholds

Centralized defaults in `NodeConfig.h`:

- High gas: filtered MQ-2 raw ADC >= 2500 for 1.5 s; clear <= 2300 for 0.5 s. Disabled during the initial 60 s MQ-2 warm-up.
- High temperature: valid DHT22 value >= 50.0 C for 1.0 s; clear <= 47.0 C for 0.5 s.
- Flame: active-low digital detection for 0.1 s; clear for 0.5 s.

These are engineering defaults, not calibrated environmental certification limits. Characterize the installed MQ-2 and environment before safety-critical use.

## TFT anti-flicker strategy

The normal frame is drawn once. Numeric/status regions are cleared with small `fillRect()` calls only when their cached text changes. A full-screen draw occurs only at boot, on entry to an alarm screen, or once when returning from alarm to the normal frame. The display does not call `fillScreen()` on every refresh.

## Build

Requirements: PlatformIO and the libraries listed in `platformio.ini`.

The configured `upload_port` and `monitor_port` are `COM7`, which is specific to the current developer machine. Adjust those port values when building or uploading from another machine; do not change the validated flash, partition, or PSRAM configuration.

```powershell
pio run -t clean
pio run
```

The environment preserves:

```ini
board_upload.flash_size = 16MB
board_build.flash_size = 16MB
board_build.partitions = default_16MB.csv
board_build.arduino.memory_type = qio_opi
build_flags =
    -DBOARD_HAS_PSRAM
```

Upload only after reviewing the build and hardware. The preserved known-good baseline is at `docs/bringup/FINAL_INTEGRATED_HARDWARE_TEST.cpp`; it is documentation and is not compiled.

See [docs/COMMUNICATION_ARCHITECTURE.md](docs/COMMUNICATION_ARCHITECTURE.md) and [docs/API.md](docs/API.md) for the detailed link model and API contract.

## Project Developer

**Md. Habibur Rahman Habib**<br>
**Undergraduate Student & Research Assistant**<br>
Department of Electrical and Electronic Engineering<br>
School of Engineering, Technology and Sciences<br>
Independent University, Bangladesh<br>
Dhaka, Bangladesh

**Project Developer — CPS Node V1**
