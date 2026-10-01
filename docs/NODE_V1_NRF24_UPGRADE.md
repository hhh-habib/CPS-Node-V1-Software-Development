# CPS Node V1 nRF24 Upgrade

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
