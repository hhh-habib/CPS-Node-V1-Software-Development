# CPS Node V1 ? Stage 5A standalone

CPS Node V1 is a fixed environmental cyber-physical system (CPS) node. An ESP32-S3
N16R8 reads temperature, humidity, gas/smoke ADC values and flame status, evaluates
local alarms, and presents them on a TFT and an embedded browser dashboard.
Wi-Fi provides dashboard access; nRF24 provides local radio health and PIKU peer
visibility.

**Release status:** owner-reported supervised physical functional PASS on
2026-10-02 for executable `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.
Firmware/schema remain `1.1.0`. Release tag:
`nodev1-stage5a-standalone-physical-validated-20261002`.

## What is installed

| Hardware | Purpose |
|---|---|
| ESP32-S3 N16R8 | Controller; configured 16 MB flash and 8 MB OPI PSRAM |
| DHT22 | Temperature and humidity |
| MQ-2 through existing analog protection | Gas/smoke raw and filtered ADC counts; no ppm claim |
| Active-low flame sensor | Digital flame indication |
| ST7735S TFT | Environment, alarm, network and radio status |
| nRF24L01+PA+LNA on regulated adapter | Shared-SPI radio listener and peer diagnostics |

SG90, HC-SR04, radar and directional-head control are retired. The exact
[current GPIO and power map](docs/HARDWARE_INTERFACE_AND_PINMAP.md) assigns
MQ-2/DHT22/flame to GPIO4/5/6, TFT RST/D-C/CS to GPIO8/9/10, shared SPI
MOSI/SCK/MISO to GPIO11/12/13, and nRF CE/CSN to GPIO14/15. GPIO16 is free/reserved.

The 5 V buck rail feeds ESP32 5VIN, TFT VCC, MQ-2 and the regulated nRF adapter
input. ESP32 3V3 feeds DHT22, flame and TFT backlight. All share ground; the
radio's adapter input is not a direct 5 V connection to a bare nRF24 module.

## How information moves

```text
Sensors -> SensorManager / SafetyManager -> Telemetry -> TFT + web dashboard
STA + SoftAP -> embedded HTTP/JSON dashboard
Shared SPI -> TFT + nRF24, with separate chip selects
```

The TFT alternates environment and network pages, showing actual connected STA
Wi-Fi name and current IP, separate SoftAP name/IP, local radio READY/ERROR and
peer state. Alarms take priority over normal pages. Changed fields use partial
redraws.

## Open the dashboard

1. Power the node and read its network page on the TFT.
2. On the same router network, open `http://<STA-IP>/` using the live STA address.
3. If STA is unavailable, join the node's SoftAP shown on the TFT using the owner's
   provisioning information and open `http://192.168.10.1/`.
4. When STA mDNS is active and your network supports it, `http://node-v1.local/`
   is another option.

The self-contained dashboard has Overview, Environment, Communication and System
views. Its System view provisions Wi-Fi. SoftAP stays active during STA loss and
recovery; a disconnected STA IP is shown as unavailable. Recovery updates the
current IP rather than reusing a hard-coded router address.

A new Wi-Fi configuration is a candidate until it remains connected with a usable
IP for the configured confirmation period and its storage write succeeds. It then
becomes last known good (LKG). Candidate failure restores the previous LKG when
available. Disconnect retains LKG and stops retries; Forget attempts to erase it.
See [Communication Architecture](docs/COMMUNICATION_ARCHITECTURE.md) for details.

## What the nRF link does

Local `READY` means the chip was detected/configured and its listener started.
Peer `ONLINE` means a recognized PIKU heartbeat/status packet is fresh; it is
separate from local readiness. `UNSEEN` and `STALE` explain absent/expired peer
evidence. Radio failures return to paced recovery while the loop continues
sensing, safety, Wi-Fi, HTTP and TFT service.

The owner reports mutual Node V1/PIKU peer visibility and automatic rediscovery
after PIKU reboot without reflashing. The initial RF failure was traced to
**two defective nRF jumper wires on PIKU 2.1 Rev A**; replacing them restored the
link. Software hardening alone did not fix that wiring fault.

The standalone loop listens and exposes diagnostics. It does not perform final
coordinator Manual robot driving or periodically transmit application heartbeats.

## What was validated

- **Software verified:** PlatformIO build; 22 automated source contracts with no
  skips; embedded JavaScript parse; source-freeze and documentation checks.
- **Owner-reported physical PASS:** boot, sensors, TFT, embedded dashboard,
  STA/SoftAP, live-IP access and recovery, candidate/LKG exercise, local radio
  READY, peer ONLINE, reboot/reacquisition and coexistence without an observed
  functional regression during supervised tests.
- **Not established:** numerical RF latency, loss, range, reconnect distributions,
  long-duration reliability or rail transient behavior.

See the [testing overview](docs/TESTING_AND_VALIDATION.md) and
[dated physical report](docs/STAGE5A_PHYSICAL_VALIDATION.md). Alarm thresholds are
engineering defaults; raw MQ-2 readings are not calibrated gas concentration.

## Build and check

Use PlatformIO and the dependencies in the frozen `platformio.ini`:

```powershell
pio run -e esp32-s3-n16r8
python -B -m unittest discover -s tests -v
git diff --check
```

The final build uses 48,480 bytes RAM and 867,865 bytes application flash, matching
the validated executable. COM7 upload/monitor settings are workstation-specific;
this release task does not upload hardware.

## Documentation map

| Read this | For |
|---|---|
| [Software Explanation](SOFTWARE_EXPLANATION.md) | Beginner-friendly startup, sensing and recovery walkthrough |
| [Software Architecture](SOFTWARE_ARCHITECTURE.md) | Actual managers, scheduling, state and shared SPI ownership |
| [Communication Architecture](docs/COMMUNICATION_ARCHITECTURE.md) | STA/SoftAP, LKG, HTTP and RF contracts |
| [API](docs/API.md) | Exact routes, fields and error meanings |
| [Hardware Interface and Pin Map](docs/HARDWARE_INTERFACE_AND_PINMAP.md) | Current authoritative GPIO/power interface |
| [Testing and Validation](docs/TESTING_AND_VALIDATION.md) | Software, owner report and measurement boundaries |
| [Stage 5A Physical Validation](docs/STAGE5A_PHYSICAL_VALIDATION.md) | Owner-reported release evidence and defective-wire finding |
| [Changelog](CHANGELOG.md) | Engineering progression and release scope |
| [nRF Upgrade](docs/NODE_V1_NRF24_UPGRADE.md) | Completed migration and original verification record |
| [Migration Notes](MIGRATION_NOTES.md) | Original rationale with current status notice |
| [Historical Hardware Validation](FINAL_HARDWARE_VALIDATION.md) | Preserved pre-nRF SG90/HC-SR04 evidence |
| [Historical Paper Software Audit](docs/NODE_V1_SOFTWARE_AUDIT_FOR_PAPER.md) | Preserved earlier analysis; not a current implementation specification |
| [Hardening Software Verification](docs/STAGE5A_STANDALONE_HARDENING_SOFTWARE_VERIFICATION.md) | Dated 2026-10-01 software checkpoint |
| [Documentation Consistency Review](docs/DOCUMENTATION_CONSISTENCY_REVIEW.md) | Current/historical classification and release review |

The companion [Physical Development repository](https://github.com/hhh-habib/CPS-Node-V1-Physical-Development)
holds physical design and historical evidence; it has not been synchronized by
this release task.

## What comes next

Stage 5A validates the standalone foundation before Stage 5B Coordinator
Integration. Next is Node V1 Physical Development synchronization, then coordinator
integration, then the combined four-page CPS dashboard. Standalone firmware has
no `/cps` route. These next steps are not part of the released implementation.

## Project developer

Md. Habibur Rahman Habib, Undergraduate Student & Research Assistant,
Department of Electrical and Electronic Engineering, School of Engineering,
Technology and Sciences, Independent University, Bangladesh, Dhaka.
