# CPS Node V1 nRF24 Upgrade

## Release status — migration complete

Stage 5A executable `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b` is frozen and
owner-reported physically validated on 2026-10-02. The migration checkpoint is
`1dbbaba20d074598492d59f8d1ec5b1987184e86`.

The original migration record below is preserved. Its one-shot initialization
description and unverified physical checklist describe that earlier checkpoint.
Stage 5A adds paced initialization recovery/runtime health checks, honest local
READY versus peer freshness, live TFT STA/AP information, candidate/LKG Wi-Fi,
and HTTP/radio service around slower DHT work. Its fixed GPIO and RF packet
contract remain as described below.

The owner reports local READY, peer ONLINE on both dashboards and reboot
reacquisition after replacing two defective nRF jumper wires on PIKU 2.1 Rev A.
Software hardening alone did not fix that physical fault. No measured RF latency,
loss, range or reliability claim is added.

Current details: [Software Architecture](../SOFTWARE_ARCHITECTURE.md),
[Communication Architecture](COMMUNICATION_ARCHITECTURE.md),
[Hardware Interface](HARDWARE_INTERFACE_AND_PINMAP.md),
[Testing Overview](TESTING_AND_VALIDATION.md), and
[Physical Validation](STAGE5A_PHYSICAL_VALIDATION.md).
Standalone coordinator Manual driving remains future Stage 5B work.

## Original migration record

## Scope and role

The September 8 demo reformation removes the physically retired SG90 and HC-SR04 from production firmware. CPS Node V1 is now a fixed environmental sensing, safety, local-display, HTTP/Wi-Fi, and nRF24 communication node. Historical bring-up and validation records for the earlier directional hardware remain unchanged.

## Current hardware map

| Function | GPIO |
|---|---:|
| MQ-2 analog | 4 |
| DHT22 data | 5 |
| Flame digital | 6 |
| TFT reset / D-C / CS | 8 / 9 / 10 |
| Shared SPI MOSI / SCK / MISO | 11 / 12 / 13 |
| nRF24 CE / CSN | 14 / 15 |
| Former servo GPIO | 16, now free/reserved |

The ST7735S and nRF24 use the same ESP32 hardware `SPI` object. `DisplayManager` initializes the bus once with SCK 12, MISO 13 and MOSI 11 before `RadioManager` begins. The two peripherals retain independent chip-select lines.

## Software change

`RadarManager`, `ServoScanner`, the ultrasonic state machine, radar commands, radar telemetry and radar dashboard were removed. `RadioManager` was added for one-shot fail-safe RF24 initialization, bounded receive polling, future transmit support, counters and hardware/peer state.

RF24 1.6.1 is configured for a conservative 4 MHz SPI clock, channel 76, 250 kbps, 16-bit CRC, auto acknowledgement, retry delay/count 5/8, and `RF24_PA_LOW`. The explicit 5-byte receive/write addresses are `NV101` and `P21RA`. The version-1 fixed-width packet is 12 bytes and compile-time limited to the nRF24 32-byte maximum.

## Verification state

- Verified: clean PlatformIO production build resolves RF24 1.6.1 and succeeds with the preserved 16 MB flash / OPI PSRAM configuration.
- Verified: static production searches find no manager, servo, ultrasonic, radar command, radar canvas, or removed telemetry dependencies.
- Verified: dashboard JavaScript parses successfully with the installed Deno runtime.
- Observed: PlatformIO device enumeration returned no serial devices on this workstation during the mission.
- Unverified: physical nRF24 chip detection, shared-bus runtime coexistence, sensor/TFT/Wi-Fi runtime behavior, dashboard HTTP behavior, and watchdog stability require connected CPS Node V1 hardware.
- Unverified: peer discovery and RF packet exchange require PIKU 2.1 Rev A or another configured nRF24 peer. Zero RX packets and `PEER UNSEEN` are expected until then.

No RF packet-exchange claim is made by this upgrade.
