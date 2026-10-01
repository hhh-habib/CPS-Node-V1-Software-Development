# Stage 5A standalone hardening - software verification

> **Historical software checkpoint, 2026-10-01.** The physical status and local
> main/release statements below describe that mission at its completion. The
> resulting executable is `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`. On 2026-10-02
> the owner reported supervised physical functional PASS; see
> [Stage 5A Physical Validation](STAGE5A_PHYSICAL_VALIDATION.md) and
> [Testing and Validation](TESTING_AND_VALIDATION.md). This notice does not
> retroactively turn the original software verification into a hardware test.

Date: 2026-10-01 (Asia/Dhaka). Outcome: **SOFTWARE-READY PHYSICAL TEST CANDIDATE**.
Physical outcome: **UNVERIFIED**. No hardware upload, push, merge, release tag,
coordinator integration, robot change, or combined dashboard work was performed.

## Baseline and preservation

- Original branch/HEAD: `main`, `72714e76f77bbf98ad67be4f273d75a8628b76fd`.
- Feature branch: `codex/nodev1-stage5a-hardening-20261001`.
- Untouched migrated tree: `pio run -e esp32-s3-n16r8` PASS.
- Migration checkpoint: `1dbbaba20d074598492d59f8d1ec5b1987184e86`.
- Checkpoint subject: `Checkpoint Node V1 nRF migration before Stage 5A hardening`.
- Exact preserved migration diff: `git diff --ignore-space-at-eol 72714e7 1dbbaba`.
  This local commit contains 25 files, 509 insertions and 990 deletions; real
  semantic changes were checked separately from LF/CRLF warnings.
- The final hardening commit is the commit containing this record; its exact hash
  is reported in the task handoff. Local `main` remains at the original baseline.
- `.vscode/extensions.json` has an unrelated pre-existing recommendation change;
  untracked `AGENTS.md` is local guidance. Both were preserved byte-for-byte and
  excluded from both commits. No generated files or new credential values were staged.

Checkpoint inventory (M=modified, A=added, D=deleted):

```text
M README.md
M docs/API.md
M docs/COMMUNICATION_ARCHITECTURE.md
A docs/NODE_V1_NRF24_UPGRADE.md
M include/CommunicationManager.h
M include/CommunicationTypes.h
M include/DisplayManager.h
M include/NodeConfig.h
M include/PinConfig.h
D include/RadarManager.h
A include/RadioManager.h
A include/RadioTypes.h
D include/ServoScanner.h
M include/TelemetryManager.h
M platformio.ini
M src/CommunicationManager.cpp
M src/DisplayManager.cpp
M src/NetworkManager.cpp
D src/RadarManager.cpp
A src/RadioManager.cpp
D src/ServoScanner.cpp
M src/TelemetryManager.cpp
M src/WebDashboard.cpp
M src/WebDashboardAssets.cpp
M src/main.cpp
```

## Exact Stage 5A files

```text
include/DisplayManager.h
include/NetworkManager.h
include/NodeConfig.h
include/RadioManager.h
include/RadioTypes.h
include/SensorManager.h
src/CommunicationManager.cpp
src/DisplayManager.cpp
src/NetworkManager.cpp
src/RadioManager.cpp
src/SensorManager.cpp
src/TelemetryManager.cpp
src/main.cpp
tests/test_stage5a_contracts.py
docs/STAGE5A_STANDALONE_HARDENING_SOFTWARE_VERIFICATION.md
```

## Owner-reported current physical baseline

ESP32-S3 N16R8. MQ-2 GPIO4; DHT22 GPIO5; flame GPIO6; TFT RST/DC/CS
GPIO8/9/10; shared MOSI/SCK/MISO GPIO11/12/13; nRF CE/CSN GPIO14/15;
GPIO16 free/reserved. SG90 and HC-SR04 are physically retired.

The 5 V buck rail supplies ESP32 5VIN, TFT VCC, MQ-2 VCC, and the **nRF24
PA+LNA regulated adapter/base-board input**, with its SMA antenna fitted.
This is not 5 V directly applied to a bare nRF24 module. ESP32 3V3 supplies
DHT22, flame sensor, and TFT backlight. Grounds are common; the existing
MQ-2 analog divider/interface protection is preserved. These are owner-reported
facts, not electrical measurements made by this software task.

## Radio and shared SPI

DisplayManager retains the one explicit pin-mapped `SPI.begin()` before TFT init.
Both TFT CS and nRF CSN are HIGH and nRF CE LOW before bus initialization. The
CS lines are explicitly inactive after TFT initialization and before radio init.
RF24 uses `begin(&SPI)`, which does not initialize the bus. The installed Adafruit
library calls `SPI.begin()` internally; the installed ESP32 SPI implementation
returns immediately when already initialized, so it does not remap/restart it.
All radio/display work remains sequential in the cooperative loop, using the
libraries' SPI transactions and independent chip selects. No new SPI abstraction
or background bus user was introduced.

Initialization checks RF24 begin, chip detection, channel, data rate and CRC
configuration before exposing READY/listening. Failure leaves ERROR and continues
all node services. Recovery schedules at most one initialization attempt per
5-second interval, with no application delay, restart, recursion or retry loop.
Health checks occur once per second; detected loss clears READY/listening and
enters the same paced recovery. Successful recovery clears consecutive failures
and advances its counter. Failure logging occurs on state/reason transitions and
roughly once per minute for persistent initialization failure.

RF24 1.6.1 itself retains its existing 5 ms initialization settling delay and
approximately 5 ms power-up settling delay. Recovery scheduling is nonblocking;
each driver initialization is a short bounded synchronous call, not a zero-latency
operation. Physical loop/HTTP timing remains to be measured. TFT is never
reinitialized during radio recovery.

RX processing is bounded to four FIFO attempts per radio service pass, including
invalid lengths. Invalid FIFO entries are flushed and end that pass without log
flooding. Peer presence requires a complete 12-byte version-1 PIKU heartbeat/status;
heartbeat evidence has separate counters/timestamps. Hardware READY does not
imply peer presence or successful ACK. A never-seen peer remains UNSEEN; an aged
or locally unavailable peer reports the preserved STALE state.

Read-only coordinator comparison PASS: version 1, channel 76, 250 kbps, 5-byte
`NV101`/`P21RA` addresses, packed 12-byte field types/offsets, 16-bit CRC, auto ACK
and dynamic payloads agree. Standalone `alarmMask`/`reserved` occupy the same wire
bytes as coordinator `payload0`/`payload1`; no command semantics were ported.
LOW PA and standalone retry delay/count 5/8 are unchanged. The coordinator's
retry count 3 is a local retransmission policy difference, not a wire mismatch.

## TFT, Wi-Fi and compatibility

The existing environment page and new network page alternate every 5 seconds,
checked at the existing 400 ms TFT cadence. Alarm presentation overrides both.
Network fields use cached partial redraws; full frame redraws occur only on page
or alarm transitions. Two SSID lines fit the complete 32-byte names. The page
shows actual connected SSID, STA status, current Node STA IP, separate AP status,
SSID/IP, nRF hardware and peer state.

STA reachability requires a real connection and nonzero current `WiFi.localIP()`.
Telemetry returns `0.0.0.0` when unavailable; TFT shows `STA IP -- UNAVAILABLE`.
IP and SSID are queried live, with no retained reachable IP and no gateway
substitution. Changed DHCP addresses update on the next visible network-page
refresh. AP IP comes separately from `WiFi.softAPIP()`; configured AP identity
and address remain `IUB-IRCPS` / `192.168.10.1`, with actual AP IP displayed.

Submitted STA credentials stay in RAM as a candidate. They are promoted only
after a continuous 3-second successful association with usable IP on the actual
candidate AP. Loss resets confirmation. Authentication failure or a 20-second
association timeout restores previous LKG immediately when available; otherwise
STA becomes not configured and AP access remains. These two timings match the
read-only coordinator; existing 15-second reconnect pacing is unchanged.
Driver auto-reconnect is disabled so one deterministic manager owns retries.

Promotion commits one length-prefixed SSID/password NVS entry under `node-wifi/lkg`
and checks the write result. Failed persistence falls back without repeated
flash writes. The existing `ssid`/`password` keys are accepted as upgrade fallback
when no new record exists; their past connection success is not retrospectively
verified. Old keys remain intact for firmware rollback, which may therefore use
the older saved network. Disconnect cancels a candidate and suppresses STA retries
until a new Connect or reboot, retaining LKG. Forget clears the namespace; failed
clearing reports `FORGET_SAVE_FAILED` and HTTP 500 `forget_save_failed` instead of
claiming success. No password is returned in telemetry or printed by node logs.
mDNS is stopped on lost connectivity, handoff, Disconnect and Forget, and is
started again only with a real STA connection/address.

SensorManager now exposes fast/background scheduling separately. Network, radio
and HTTP service run before and after the existing DHT read; safety evaluates
new values before the second HTTP pass and display. Acquisition bodies, intervals,
validity/freshness, MQ-2 filter/warm-up, thresholds and SafetyManager are preserved.
Wi-Fi scans remain asynchronous and requested by HTTP, not repeated in the loop.
JSON is still constructed on telemetry requests, not every loop. No new hot-path
delay, busy wait, task, aggressive reconnect tuning or full-system reset exists.

All existing JSON field names and routes remain. Schema/firmware version remain
1.1.0 because additions are backward-compatible: nRF init/error/recovery/invalid-RX
and heartbeat diagnostics, STA candidate/LKG/retry/error diagnostics, AP active.
Routes: `/`, `/dashboard.css`, `/dashboard.js`, `/api/telemetry`, `/api/ping`,
`/api/wifi/scan`, `/api/wifi/connect`, `/api/wifi/disconnect`, `/api/wifi/forget`.
Root dashboard serves both interfaces. No `/cps`, robot controls or Robot 2 fields.
The existing `capabilities.radar=false` is retained only for compatibility.

## Software gates and resources

| Gate | Result |
|---|---|
| Untouched migrated baseline build | PASS |
| Final `pio run -e esp32-s3-n16r8` | PASS |
| `python -B -m unittest discover -s tests -v` | 22 PASS, no skips |
| Embedded full dashboard JS parsed by installed Deno `new Function(...)` | PASS |
| `git diff --check` and staged whitespace check | PASS |
| Entire existing telemetry field-name set preserved | PASS |
| Protected pin map, safety, acquisition semantics and old documents preserved | PASS |
| Both reference repositories' tracked-file SHA-256 and Git status unchanged | PASS |

Tests are lightweight Python source-contract regressions plus actual JS syntax
parsing. They do not execute ESP32 drivers, NVS fault injection or RF exchanges.
No prior dedicated automated test suite was found. No new compiler warnings
appeared. Git's pre-existing LF-to-CRLF notices remain editor/workstation notices.
The generic PlatformIO board banner says N8/no PSRAM; preserved explicit 16 MB
flash/qio_opi/BOARD_HAS_PSRAM overrides remain the production configuration.

| Resource | Migration baseline | Stage 5A | Change |
|---|---:|---:|---:|
| Static RAM / 327680 bytes | 48264 (14.7%) | 48480 (14.8%) | +216 (+0.45%) |
| Application flash / 6553600 bytes | 862673 (13.2%) | 867865 (13.2%) | +5192 (+0.60%) |

Growth is small and attributable to state, text caches, diagnostics and policy.
These are linker accounting, not physical free-heap/PSRAM or runtime measurements.

## Senior embedded review

All PASS entries below concern software design/source/build evidence only.

| Item | Software result | Evidence |
|---|---|---|
| A Migration preserved | PASS | Exact local checkpoint before hardening |
| B Retired hardware absent | PASS | Production source/build checks |
| C Pin map preserved | PASS | Exact unique GPIO contract |
| D Shared SPI ownership | PASS | Safe selects, one owner, sequential transactions |
| E Radio failure nonfatal | PASS | Error return; other services continue |
| F Bounded reacquisition | PASS | One attempt/5 s; health check/1 s |
| G RF contract preserved | PASS | Read-only contract comparison |
| H Live STA state/IP | PASS | Current Wi-Fi getters and network page |
| I Stale reachable IP suppressed | PASS | Connection/address gate; unavailable display |
| J Separate AP identity/IP | PASS | Dedicated AP getters/labels |
| K Candidate/LKG policy | PASS | Stable confirmation, fallback, single NVS promotion |
| L AP during STA recovery | PASS | AP+STA retained; no AP shutdown path |
| M mDNS actual state | PASS | Connectivity-gated start/stop |
| N HTTP responsiveness by design | PASS | Bounded work and service around DHT; latency unmeasured |
| O Sensor/safety semantics | PASS | Acquisition bodies and SafetyManager unchanged |
| P API/telemetry compatibility | PASS | Existing fields/routes; additive diagnostics |
| Q No blocking retry loop | PASS | Elapsed-time pacing; intrinsic RF24 settling disclosed |
| R Maintainable scope | PASS | Existing managers; standard-library tests |
| S Honest physical claims | PASS | All physical results explicitly unverified |

## Supervised physical checklist - pending

Record firmware commit, wiring checks, actual displayed IPs, serial/telemetry
evidence and observed failures. Review/build/upload is a separate supervised
step. Do not infer physical PASS from this record or reconnect live wiring.

1. **Power/wiring before radio debugging:** with power removed verify common
   ground, antenna fitted, CE14, CSN15, SCK12, MOSI11, MISO13, TFT CS10. Under
   supervised measurement check regulated adapter INPUT approximately 5 V as
   designed. Confirm regulated radio supply and rail stability as needed; no
   direct bare-module 5 V connection. Retain the existing MQ-2 protection.
2. **PIKU OFF:** power Node V1; verify TFT, DHT22/MQ-2/flame sampling, root web
   dashboard and uptime continue. Allow MQ-2 warm-up. Require local nRF READY,
   chip_detected/initialized/listening true with peer UNSEEN and no fabricated
   heartbeat/ACK. If ERROR, inspect adapter power/wiring first; record retry/error
   counters and continuing HTTP/sensor service. Do not change RF addresses/channel.
3. **TFT/network:** connect a valid STA candidate; compare displayed SSID and
   Node STA IP with `/api/telemetry` and router DHCP allocation. Open
   `http://<displayed-STA-IP>/`. Disconnect/power off router: old STA IP must
   become unavailable and SoftAP dashboard must remain reachable at displayed AP
   IP. Restore router: require automatic connected state and root access. Change
   DHCP lease/address safely: require automatic TFT update to the new Node IP.
4. **Candidate/LKG:** establish a valid candidate, wait for candidate_active=false,
   reboot and verify saved connection. Submit a bad candidate: require failure
   or timeout and previous LKG restoration without losing AP. Test short-lived
   success followed by loss before 3 s: no promotion. Test Disconnect retains
   credentials and suppresses retries; test Forget intentionally, then reboot
   and require NOT_CONFIGURED with AP still available. Avoid recording passwords.
5. **nRF peer:** power Robot 1; require incrementing RX and heartbeat evidence,
   heartbeat_ever_seen true and peer ONLINE. Power off Robot 1: require STALE
   after freshness expires. Power-cycle Robot 1 and Node V1 independently:
   require detection/listening and peer recovery without reflashing. Temporary
   initialization recovery requires a separately approved safe bench method;
   no arbitrary hot-plug guarantee is claimed.
6. **Coexistence:** run TFT pages, sensors, web polling/ping, Wi-Fi and nRF together.
   Check display corruption, HTTP stalls, uptime/reset continuity, resource trend,
   real heartbeat freshness and honest ACK counters. Verify alarm overrides the
   network page using supervised safe sensor stimulation; restore normal pages.
   Record response timing during DHT reads, radio retry and NVS promotion. Do
   not call this a measured responsiveness/stability PASS without observations.

Remaining physical unknowns: chip detection on the installed assembly, rail
measurements/noise, wiring integrity, shared-SPI electrical/runtime coexistence,
DHCP/router transitions, AP+STA client behavior, NVS recovery under actual power
loss, RF heartbeat reception/range, ACK behavior, alarm/display readability,
HTTP timing, heap/PSRAM trend and watchdog stability.

Research Continuity V1 mission: `mission-20261001-222654-2af11455`.
Professional synchronization of README, old validation, paper/audit records and
the Physical Development project remains deferred until physical Stage 5A passes.
