# CPS Node V1 API ? Stage 5A standalone

This is the source contract of executable
`8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`. The same port-80 HTTP server serves
STA and SoftAP. Firmware and telemetry schema remain `1.1.0`.
Read [Communication Architecture](COMMUNICATION_ARCHITECTURE.md) for recovery policy.

## Routes

| Method | Route | Response |
|---|---|---|
| GET | `/` | 200 embedded dashboard HTML |
| GET | `/dashboard.css` | 200 embedded CSS |
| GET | `/dashboard.js` | 200 embedded JavaScript |
| GET | `/api/telemetry` | 200 JSON current manager state |
| GET | `/api/ping` | 200 JSON ping context |
| GET | `/api/wifi/scan` | 200 JSON scan progress/results |
| POST | `/api/wifi/connect` | 202 accepted candidate; 400 invalid submission |
| POST | `/api/wifi/disconnect` | 200 retained LKG, retries disabled |
| POST | `/api/wifi/forget` | 200 forgotten; 500 storage-clear failure |
| Unhandled | Unknown route | 404 `{"ok":false,"error":"not_found"}` |

The production routes are registered in `src/CommunicationManager.cpp` and
`src/WebDashboard.cpp`. Old radar/head-command routes, including `/api/command`,
are retired historical behavior. No `/cps` or final coordinator driving API exists.

## Provisioning and ping responses

Connect accepts form arguments (not a JSON request body): required `ssid`,
optional `password`. The trimmed SSID must contain 1?32 bytes as represented by
Arduino `String.length()`; password length must be <= 64. Empty password for the
same LKG SSID reuses its saved password; otherwise it is submitted as empty.
The HTTP response is `{"ok":true,"status":"CONNECTING"}`, not proof of connection
or persistence. Follow `wifi.sta` telemetry for the outcome.

Disconnect has no required arguments and returns
`{"ok":true,"status":"DISCONNECTED"}`. Forget returns
`{"ok":true,"status":"FORGOTTEN"}` only when the clear operation succeeds.
AP remains available during both operations.

| HTTP status | Error code | Meaning |
|---|---|---|
| 400 | `missing_ssid` | Required form argument absent |
| 400 | `invalid_credentials_format` | Empty/oversize trimmed SSID or oversize password |
| 500 | `forget_save_failed` | Persistent namespace clearing failed |
| 404 | `not_found` | Unhandled route |

Errors use `{"ok":false,"error":"<code>"}` and increment `communication.api_errors`.
Passwords are never returned in telemetry.

Ping returns `ok`, `node_id`, `node_ms`, `telemetry_seq`,
`telemetry_age_ms`. It measures no RF latency by itself.

Scan returns `running` and `networks`. Each result has `ssid`, `rssi`,
`channel`, `secure`. A running scan returns an empty array. A scan failure
returns `running:false`, `error:"scan_failed"`, `networks:[]` with HTTP 200.
Poll the route to retrieve the asynchronous result.

## Telemetry field reference

Names below are exact JSON field names from `src/TelemetryManager.cpp`.
Grouped rows list the fields inside the stated object.
The nested object keys are `validity` and `age_ms` inside `environment`,
and `ap` and `sta` inside `wifi`; dotted table paths show their parents.

| Object/path | Fields | Meaning |
|---|---|---|
| Root | `schema_version`, `node_id`, `node_name`, `node_role` | Schema and configured identity; role `fixed_environment_rf_node` |
| Root | `seq`, `uptime_ms`, `frame_age_ms` | Logical telemetry sequence, node uptime, age of logical sequence timestamp |
| `capabilities` | `environment`, `safety`, `wifi`, `nrf24`, `tft`, `radar` | First five true; compatibility field `radar:false` does not enable radar |
| `environment` | `temperature_c`, `humidity_pct`, `gas_raw`, `gas_filtered`, `mq2_warming_up`, `flame` | DHT quantities, MQ-2 raw/filtered ADC counts, warm-up and digital flame |
| `environment.validity` | `temperature`, `humidity`, `gas`, `flame` | Current validity flags |
| `environment.age_ms` | `temperature`, `humidity`, `gas`, `flame` | Last-valid DHT ages and latest fast-input update ages |
| `alarm` | `active`, `state`, `cause_mask`, `causes`, `summary` | SafetyManager state, cause bits/list and human summary |
| `thresholds` | `gas_alarm_raw`, `gas_clear_raw`, `temperature_alarm_c`, `temperature_clear_c` | Engineering set/clear defaults |
| `nrf24` | `hardware`, `initialized`, `chip_detected`, `listening` | Local chip/initialization/listener state, not peer proof |
| `nrf24` | `channel`, `data_rate`, `pa_level` | Configured RF settings |
| `nrf24` | `rx_packets`, `tx_success`, `tx_failure` | Received payload and send-helper counters |
| `nrf24` | `init_attempts`, `init_failures`, `consecutive_init_failures`, `recoveries`, `hardware_errors`, `invalid_rx_packets` | Initialization/recovery/validation diagnostics |
| `nrf24` | `last_error`, `init_retry_interval_ms`, `last_init_attempt_age_ms` | Radio error reason, configured retry and last-attempt age |
| `nrf24` | `heartbeat_ever_seen`, `last_heartbeat_age_ms` | Accepted PIKU heartbeat history/age |
| `nrf24` | `last_rx_age_ms`, `last_tx_age_ms` | Payload receive/send-attempt ages |
| `nrf24` | `peer`, `peer_ever_seen`, `last_packet_type`, `last_source` | Peer freshness and last recognized packet metadata |
| `wifi.ap` | `ssid`, `active`, `ip`, `clients` | Separate SoftAP identity/startup-mode-IP gate/address/client count |
| `wifi.sta` | `configured`, `connected`, `status`, `ssid`, `ip` | STA target/live state; disconnected IP `0.0.0.0` |
| `wifi.sta` | `rssi`, `channel`, `quality_pct`, `quality` | Current STA RSSI/channel and RSSI-derived UI heuristic |
| `wifi.sta` | `candidate_active`, `lkg_available`, `reconnect_enabled`, `association_attempts`, `last_error` | Candidate/saved configuration/retry policy and diagnostics |
| `wifi` | `hostname`, `mdns_active`, `mdns_url` | Configured hostname and current mDNS availability |
| `system` | `mcu`, `firmware`, `build`, `free_heap`, `free_psram`, `flash_bytes` | Runtime hardware/resources and compile date/time |
| `communication` | `telemetry_hz`, `frames_served`, `ping_requests`, `wifi_requests`, `api_errors` | Nominal sequence rate and server counters |

## Interpret state before numbers

- DHT NaN serializes as `null`. After a failed read, a prior numeric value may
  remain while its validity is false; check validity and last-valid age.
- Age helper fields return `null` if their timestamp is zero. Heartbeat age is
  `null` until `heartbeat_ever_seen`; last-init-attempt age is always numeric.
- `seq` advances at a configured 250 ms interval. JSON uses live state on request;
  `frame_age_ms` is not an atomic snapshot age for every sensor. Nominal
  `telemetry_hz` is 4.0, not measured HTTP delivery rate.
- `alarm.state` is `NORMAL` or `ALARM`; `causes` contains `FLAME`,
  `HIGH_GAS`, `HIGH_TEMPERATURE` as applicable.
- `nrf24.hardware` is `READY` or `ERROR`. `peer` is `UNSEEN`, `ONLINE`
  or `STALE`. Accepted PIKU Heartbeat/Status refreshes peer age; ONLINE requires
  initialized radio and age <= 5000 ms. Heartbeat age is separate.
- `last_packet_type` labels are `HEARTBEAT`, `STATUS`, `COMMAND`, `ACK`,
  `UNKNOWN`; `last_source` labels are `NODE-V1`, `PIKU-2.1-REV-A`, `UNKNOWN`.
  Metadata is historical last-packet information, not proof of present control.
- `rx_packets` increments before application packet validation. A received
  malformed application packet can increase both RX and invalid-RX counts.
- `tx_success`/`tx_failure` count send-helper calls, not hardware auto-ACKs.
  The standalone main loop never calls `send()`; it sends no periodic application
  heartbeat and does not drive robots.
- Radio errors include `NONE`, `CHIP_NOT_DETECTED`, `CONFIG_CHECK_FAILED`,
  `HARDWARE_LOST`. `recoveries` counts successful initialization after the first
  attempt, including recovery from initial bring-up failure.
- STA `status` is `NOT_CONFIGURED`, `DISCONNECTED`, `CONNECTING`,
  `RECONNECTING`, `AUTH_FAILED`, `NO_AP` or `CONNECTED`. During disconnected
  states `ssid` can be the target; it does not prove an actual association.
- STA `last_error` includes `NONE`, `AUTH_FAILED`, `NO_AP`,
  `CANDIDATE_TIMEOUT`, `LKG_SAVE_FAILED`, `LKG_RECORD_INVALID`,
  `FORGET_SAVE_FAILED`. After fallback it may retain the failed-candidate reason.
- `lkg_available` means a stored configuration is available, not that it is now
  connected. Legacy saved keys are accepted at boot without retrospective testing.
- `quality_pct` is clamped `2 * (rssi + 100)`, with `EXCELLENT` >=80,
  `GOOD` >=60, `FAIR` >=40, otherwise `WEAK`. Disconnected: 0 and
  `UNAVAILABLE`. It is not a success percentage, BER/SNR or measured packet loss.
- `wifi.mdns_url` is empty unless mDNS and STA are active. AP and STA IPs belong
  to different interfaces; neither is a permanently fixed router address.

Telemetry/ping include wildcard CORS headers and no-store caching directives;
provisioning responses do not establish a general cross-origin browser contract.
The prototype has plaintext HTTP with no application authentication or TLS.
Do not put real credentials into shared API examples.

See [Testing and Validation](TESTING_AND_VALIDATION.md) for evidence boundaries.
