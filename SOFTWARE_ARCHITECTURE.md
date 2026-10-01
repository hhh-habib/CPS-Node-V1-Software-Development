# CPS Node V1 software architecture

The Stage 5A standalone release freezes executable commit
`8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`. This document describes that code.
For a first walkthrough, read [How the software works](SOFTWARE_EXPLANATION.md).

## Components and state ownership

Each manager has its implementation in `src/<Name>.cpp` and declaration in
`include/<Name>.h`. `main.cpp` creates one instance of each manager globally.

| Component | Responsibility and owned state | Relationships |
|---|---|---|
| `src/main.cpp` | Startup order, cooperative loop, paced serial status | Orchestrates all managers; contains no separate alarm policy |
| `SensorManager` | DHT22 driver, MQ-2 rolling filter, flame input, `SensorSnapshot`, acquisition timestamps | Supplies readings/validity to safety, telemetry, TFT |
| `SafetyManager` | Alarm cause bits and set/clear qualification timers | Reads sensor snapshot; sole alarm authority |
| `TelemetryManager` | Logical sequence and generation timestamp; on-demand JSON serialization | Holds const references to sensors, radio, safety, network; reads HTTP statistics |
| `CommunicationManager` | Port-80 `WebServer`, `CommunicationStats`, route handling and API errors | Calls network provisioning and telemetry serialization; owns `WebDashboard` |
| `NetworkManager` | AP startup state, STA target, candidate/LKG, Preferences storage, retry/scan/mDNS state | Owns Wi-Fi policy and live network getters |
| `DisplayManager` | ST7735S driver, page/alarm state, cached field text; initial SPI setup | Reads sensors, safety, network and radio; renders without changing policy |
| `RadioManager` | RF24 driver, `RadioSnapshot`, health/retry/error state, peer timestamps | Joins initialized SPI; bounded receive polling; optional `send()` helper |
| `WebDashboard` / `WebDashboardAssets` | Registers `/` and asset routes; embeds HTML/CSS/JS | Browser polls the node API; no external asset dependency |
| `include/NodeConfig.h` | Identity, schema, timing, thresholds, Wi-Fi and RF constants | Shared configuration; secret-bearing defaults are not reproduced here |
| `include/PinConfig.h` | Production GPIO assignments | Sensor, display and radio interface authority |
| `include/RadioTypes.h` | Packed packet/enums and radio snapshot | Compile-time packet size/offset checks |
| `include/CommunicationTypes.h` | HTTP service/error counters | Communication writes; telemetry reads |

```mermaid
flowchart LR
  Sensors[SensorManager] --> Safety[SafetyManager]
  Sensors --> Telemetry[TelemetryManager]
  Safety --> Telemetry
  Network[NetworkManager] --> Telemetry
  Radio[RadioManager] --> Telemetry
  Telemetry --> HTTP[CommunicationManager / HTTP]
  HTTP --> Browser[Embedded dashboard]
  Browser -->|Wi-Fi provisioning| HTTP
  HTTP --> Network
  Sensors --> TFT[DisplayManager / TFT]
  Safety --> TFT
  Network --> TFT
  Radio --> TFT
  SPI[Shared SPI initialized by DisplayManager] --- TFT
  SPI --- Radio
```

## Startup and scheduling

Startup order is sensors, safety, display, radio, network, telemetry, HTTP.
Display initialization establishes the shared SPI bus and inactive chip selects
before the radio begins. A failed radio `begin()` does not prevent later startup.

Each loop performs fast sensing and safety, then network, radio, telemetry, HTTP.
It attempts due background DHT work, then repeats fast sensing, safety, network,
radio and HTTP before TFT and serial status. Finally it yields to the runtime.
No additional application task or preemptive priority scheme is introduced.
Safety sees the new DHT validity/value before the second HTTP service and TFT.
The synchronous DHT library call still occupies its loop turn; communication
before/after it is scheduling, not concurrent service or a timing guarantee.

| Work | Configured interval/budget |
|---|---:|
| MQ-2/flame acquisition | 100 ms |
| DHT22 attempts | 2500 ms |
| Logical telemetry sequence | 250 ms |
| TFT changed-field refresh / page switch | 400 ms / 5000 ms |
| Serial status | 3000 ms |
| STA retry / candidate confirmation / candidate timeout | 15000 / 3000 / 20000 ms |
| Radio health check / failed-init retry | 1000 / 5000 ms |
| Receive entries per radio update | At most 4 |
| Peer freshness threshold | 5000 ms |

These are source constants and service budgets. HTTP request volume and loop
execution can affect observed timing. Telemetry advances sequence once when due;
it does not replay missed periods. JSON is generated only on request from live
state, so `frame_age_ms` describes the logical sequence clock, not every sensor.

## Central safety policy

| Cause | Set condition and qualification | Clear condition and qualification |
|---|---|---|
| High gas | Filtered raw ADC >= 2500 for 1500 ms, valid and past 60000 ms warm-up | <= 2300 for 500 ms |
| High temperature | Valid temperature >= 50.0 C for 1000 ms | <= 47.0 C for 500 ms |
| Flame | Valid active-low detection for 100 ms | No detection for 500 ms |

Invalid gas or warm-up clears gas cause/timers. Invalid temperature resets its
timers and preserves the existing cause. Invalid flame input leaves its cause
unchanged. These engineering defaults are not calibrated hazard limits.

## Failure containment and shared SPI

`DisplayManager::begin()` calls `SPI.begin()` once on GPIO12/13/11 for SCK/MISO/MOSI.
TFT CS is GPIO10; nRF CSN is GPIO15; nRF CE is GPIO14. Both selects start high
and CE low. `RadioManager` uses `radio_.begin(&SPI)` rather than reinitializing
the bus. TFT and RF library transactions execute sequentially in the cooperative
loop, with separate device selects. There is no concurrent application SPI task.

Radio initialization checks chip presence, rate, channel and CRC configuration,
then returns success or failure. Failure marks local state `ERROR` and returns;
one later attempt is allowed per retry interval. A runtime health mismatch also
marks unavailable and paces recovery. Receive processing spends the same budget
on invalid entries; an invalid dynamic length flushes RX and stops that pass.
Software radio failure has no fatal wait, reboot, or shutdown of sensors, HTTP,
Wi-Fi or TFT. Electrical failure that corrupts the shared bus/power is outside
this software containment claim.

## Live network presentation and durable configuration

`NetworkManager::staConnected()` requires configured STA, enabled reconnect,
`WL_CONNECTED`, and a nonzero local IP. During a candidate it also verifies the
actually associated SSID. `staIp()` returns current `WiFi.localIP()` only through
that gate; otherwise it returns `0.0.0.0`. `DisplayManager` renders unavailable
instead of advertising that value as a usable address. AP getters use the
separate SoftAP interface; mDNS runs only with usable STA state.

Connect validates form lengths and starts a candidate without saving it.
Continuous usable candidate connectivity for the confirmation period permits
one checked `Preferences.putString("lkg", record)` in namespace `node-wifi`.
The length-prefixed SSID/password record keeps promotion in one NVS entry.
Only successful persistence changes LKG. Failure restores the prior LKG.
The disconnected candidate path handles authentication failure and the timeout;
loss of connection resets the confirmation timer. This is not a wall-clock
deadline for internet availability.

On boot the new record is loaded, with legacy `ssid`/`password` keys accepted if
no new record exists. Those older keys are not retrospectively validated and
remain available for firmware rollback. Disconnect keeps LKG and disables retries;
Forget attempts namespace erasure and exposes failure. See
[Communication Architecture](docs/COMMUNICATION_ARCHITECTURE.md) for the full flow.

## Local readiness and remote presence

`READY` describes detected/configured local hardware and a started listener.
Peer `ONLINE` requires a valid 12-byte version-1 PIKU heartbeat or status packet
within the freshness window and initialized local radio. `UNSEEN` precedes the
first accepted peer packet; `STALE` follows expiry or local radio loss after a
peer was seen. Heartbeat history/age is separate from general peer freshness.

`send()` exists as a helper but is not called by the standalone loop. Stage 5A
does not generate periodic application heartbeats or final coordinator Manual
robot commands. Packet layout compatibility is checked against the read-only
coordinator; owner-reported peer visibility is a separate physical observation.

See [API](docs/API.md), [Pin and power interface](docs/HARDWARE_INTERFACE_AND_PINMAP.md),
and [Validation](docs/TESTING_AND_VALIDATION.md). Stage 5B integration is future work.
