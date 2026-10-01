# Embedded HTTP API

Base URL is the currently used node address: normally the SoftAP address, the STA address, or the configured mDNS hostname. All assets and APIs are local; no internet/CDN is required.

## Dashboard assets

| Method | Route | Response |
|---|---|---|
| GET | `/` | Embedded SPA HTML |
| GET | `/dashboard.css` | Embedded CSS |
| GET | `/dashboard.js` | Embedded JavaScript |

For the September 8 demo build, all three routes return `Cache-Control: no-store, no-cache, must-revalidate` so an older radar dashboard cannot survive a firmware update in browser cache.

## Telemetry

### `GET /api/telemetry`

Returns the current structured telemetry frame as JSON with `Cache-Control: no-store`. Serving it increments `communication.frames_served`.

`GET /api/telemetry` and `GET /api/ping` return `Access-Control-Allow-Origin: *` for read-only cross-node dashboards. Wi-Fi configuration and all state-changing routes do not enable cross-origin access.

Top-level fields:

| Field | Type | Meaning |
|---|---|---|
| `schema_version` | string | Telemetry contract version |
| `node_id` | string | Stable identity (`NODE-V1`) |
| `node_name` | string | Human-readable identity |
| `node_role` | string | `fixed_environment_rf_node` |
| `capabilities` | object | Environment, safety, Wi-Fi, nRF24 and TFT enabled; radar disabled |
| `seq` | integer | Monotonic telemetry-frame sequence |
| `uptime_ms` | integer | Node uptime from `millis()` |
| `frame_age_ms` | integer | Age of the current 4 Hz telemetry frame |
| `environment` | object | Environmental sensor payload |
| `nrf24` | object | Radio hardware, listener, counters and peer observation |
| `alarm` | object | Authoritative server safety state |
| `thresholds` | object | Current compiled safety thresholds |
| `wifi` | object | AP/STA link state |
| `system` | object | MCU/build/memory information |
| `communication` | object | HTTP application metrics |

### Environment and safety

`environment` preserves temperature, humidity, MQ-2 raw/filtered ADC, warm-up state, flame state, validity, and age fields. MQ-2 values are not ppm. `alarm` remains controlled only by `SafetyManager`; its mask is 1 high gas, 2 high temperature, and 4 flame. Threshold fields are unchanged.

### nRF24

- `hardware`: `READY` or `ERROR`.
- `initialized`, `chip_detected`, `listening`: explicit hardware/runtime booleans.
- `channel`, `data_rate`, `pa_level`: compiled radio configuration.
- `rx_packets`, `tx_success`, `tx_failure`: monotonic counters.
- `last_rx_age_ms`, `last_tx_age_ms`: age or `null` when no event occurred.
- `peer`: `UNSEEN`, `ONLINE`, or `STALE`.
- `peer_ever_seen`, `last_packet_type`, `last_source`: received-packet metadata.

`peer: UNSEEN` with zero RX packets is expected before PIKU 2.1 Rev A is present and does not imply radio hardware failure.

### Wi-Fi, system and HTTP

`wifi` preserves AP SSID/IP/client count, STA configuration/connection/status/SSID/IP/RSSI/channel/quality, hostname and mDNS state. Saved passwords are never returned.

`system` reports MCU, firmware, build, free heap, free PSRAM and flash bytes.

`communication` reports `telemetry_hz`, `frames_served`, `ping_requests`, `wifi_requests`, and `api_errors`. The removed radar command queue and its acknowledgement metrics are not retained.

## Ping / link test

### `GET /api/ping`

Returns `ok`, node uptime and telemetry sequence. The dashboard runs 10 sequential requests and reports application-layer RTT and failed requests; this is not BER or RF packet-loss measurement.

## Wi-Fi control

- `GET /api/wifi/scan`: starts or polls an asynchronous scan and returns SSID, RSSI, channel and security presence. It never returns passwords.
- `POST /api/wifi/connect`: accepts required `ssid` and optional `password`, stores valid credentials in NVS and begins association.
- `POST /api/wifi/disconnect`: disconnects STA and suspends reconnect for the boot while retaining credentials.
- `POST /api/wifi/forget`: disconnects STA, clears stored credentials and leaves SoftAP active.

The former `POST /api/command` radar endpoint is removed.

## Errors

API errors use `{"ok":false,"error":"code"}`. Current request errors include `missing_ssid`, `invalid_credentials_format`, and `not_found`; they increment `communication.api_errors`.
