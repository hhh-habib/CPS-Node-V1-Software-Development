# Communication Architecture

## System role

CPS Node V1 is a fixed environmental sensing and safety endpoint with two independent local wireless paths:

```text
DHT22 | MQ-2 | Flame
          |
          v
SensorManager -> SafetyManager -> TelemetryManager
          |                           |
          v                           v
ST7735S local UI              Embedded HTTP/JSON server
          |                           |
          +----------- ESP32-S3 ------+
                         |
                  Wi-Fi AP + STA
                         |
                  Browser dashboard

Future PIKU 2.1 Rev A <-> nRF24L01+PA+LNA <-> RadioManager
```

The nRF24 subsystem currently initializes, configures and listens. It does not transmit periodic placeholder traffic. A peer remains `UNSEEN` until actual PIKU radio packets arrive.

## Shared SPI ownership

The ST7735S and nRF24 share one ESP32 hardware SPI object:

| Signal | GPIO | Consumers |
|---|---:|---|
| MOSI | 11 | TFT and nRF24 |
| SCK | 12 | TFT and nRF24 |
| MISO | 13 | nRF24 |
| TFT CS | 10 | TFT |
| nRF CE | 14 | nRF24 |
| nRF CSN | 15 | nRF24 |

`DisplayManager::begin()` is the sole owner of `SPI.begin()`. It initializes SCK/MISO/MOSI before `RadioManager::begin()`. RF24 begins on that same `SPI` object and does not create a competing bus-initialization path.

## Runtime data ownership

- `SensorManager` owns environmental samples and validity/freshness timestamps.
- `SafetyManager` alone converts environmental sensor truth into alarm causes.
- `NetworkManager` owns Wi-Fi credentials and AP/STA connection state.
- `RadioManager` owns RF24 hardware configuration, receive polling, future bounded transmit, counters, peer observation and last-packet metadata.
- `TelemetryManager` produces the sequenced JSON representation.
- `CommunicationManager` owns the HTTP server, service counters and Wi-Fi provisioning routes.
- Browser JavaScript renders node truth and never duplicates alarm thresholds.

## Failure isolation

A failed RF24 `begin()` performs one diagnostic report and returns. There is no infinite retry, fatal loop or multi-second delay. Environmental acquisition, alarm evaluation, TFT presentation, AP+STA recovery, telemetry and HTTP remain active. Radio status never enters the environmental alarm mask.

## nRF24 baseline

| Setting | Value |
|---|---|
| Channel | 76 |
| SPI clock | 4 MHz |
| Data rate | 250 kbps |
| PA level | LOW |
| Auto acknowledgement | Enabled |
| CRC | 16 bit |
| Retry delay/count | 5 / 8 |
| Node receive address | `NV101` (5 bytes) |
| PIKU address | `P21RA` (5 bytes) |

The 12-byte versioned `RadioPacket` uses fixed-width fields and has compile-time checks that keep it within the nRF24 32-byte payload limit. Packet exchange is not considered verified until a second radio is tested.

## HTTP and Wi-Fi topology

The ESP32 remains in `WIFI_AP_STA`. A failed STA association does not remove the local SoftAP path. Saved STA credentials remain in NVS and are never returned by the API. The retained local HTTP routes are dashboard HTML/CSS/JS, telemetry, ping, and Wi-Fi scan/connect/disconnect/forget. The radar command endpoint is removed.

## Timing

| Activity | Nominal timing |
|---|---:|
| Browser telemetry polling | 250 ms, one request in flight |
| Node telemetry sequence update | 250 ms (4 Hz) |
| Fast environmental inputs | 100 ms |
| DHT22 read | 2500 ms |
| TFT update eligibility | 400 ms |
| Radio receive polling | Cooperative main loop |

All schedules use rollover-safe unsigned elapsed-time comparisons. No FreeRTOS tasks, mesh layer, MQTT or continuous radio heartbeat was added.
