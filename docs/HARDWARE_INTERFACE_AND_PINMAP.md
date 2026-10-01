# Current hardware interface and pin map

This is the current Stage 5A interface authority for the ESP32-S3 N16R8 node.
The owner reported physical functional validation on 2026-10-02 for frozen
executable `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`. The earlier
[hardware validation](../FINAL_HARDWARE_VALIDATION.md) is historical pre-nRF evidence.

## GPIO and software ownership

| Interface | GPIO | Software owner |
|---|---:|---|
| MQ-2 analog, through existing divider/interface protection | 4 | `SensorManager` |
| DHT22 data | 5 | `SensorManager` / DHT library |
| Flame digital, active low | 6 | `SensorManager` |
| TFT reset | 8 | `DisplayManager` / ST7735 library |
| TFT data/command | 9 | `DisplayManager` / ST7735 library |
| TFT chip select (CS) | 10 | `DisplayManager` / ST7735 library |
| Shared SPI MOSI | 11 | Display initializes bus; TFT and RF24 use it |
| Shared SPI SCK | 12 | Display initializes bus; TFT and RF24 use it |
| Shared SPI MISO | 13 | Shared bus return, used by nRF24 |
| nRF24 chip enable (CE) | 14 | `RadioManager` / RF24 |
| nRF24 chip select (CSN) | 15 | `RadioManager` / RF24 |
| Free/reserved; former servo signal | 16 | Unassigned |

`include/PinConfig.h` owns production assignments; `include/NodeConfig.h` owns
interface settings. The ST7735S is 128 x 160, initialized with `INITR_BLACKTAB`
and rotation 3 (landscape presentation). The validated PlatformIO configuration
retains 16 MB flash, `default_16MB.csv`, `qio_opi`, and `BOARD_HAS_PSRAM` for N16R8.

## Shared Serial Peripheral Interface (SPI)

The TFT and radio share MOSI/SCK/MISO wiring and the ESP32 `SPI` object, with
independent selects: TFT CS GPIO10 and nRF CSN GPIO15. CE GPIO14 controls radio
operation and is not a bus chip select. Display startup initializes the bus
before the radio joins it; selects start inactive high and CE starts low.
Library transactions run sequentially in the cooperative loop. RF24 uses a
configured 4 MHz SPI speed. There is no second application-owned SPI bus.

## Power connections

| Supply | Current load/input |
|---|---|
| 5 V buck rail | ESP32-S3 through 5VIN |
| 5 V buck rail | TFT VCC |
| 5 V buck rail | MQ-2 VCC |
| 5 V buck rail | nRF24 PA+LNA regulated adapter/base-board input |
| ESP32 3V3 | DHT22 supply |
| ESP32 3V3 | Flame sensor supply |
| ESP32 3V3 | TFT backlight |
| Common ground | ESP32, sensors, TFT and radio adapter |

The radio is installed on a regulated adapter/base board. The 5 V connection is
to that adapter input; it is **not direct 5 V power to a bare nRF24 module**.
Do not infer signal-voltage tolerance from an adapter's supply-input rating.

The existing MQ-2 divider/interface protection between analog output and GPIO4
remains part of the physical design. MQ-2 telemetry is raw/filtered ADC counts,
not ppm. The historical divider sketch is retained as evidence, not a new claim
of measured analog margin. Current draw, ripple and transient behavior were not
established by this release's functional report.

## Retired hardware

SG90 and HC-SR04 are retired. GPIO14/15 are CE/CSN and GPIO16 is free/reserved.
Servo, ultrasonic, radar, scan-head and directional-head control are absent from
current production functionality. Their old pin assignments and bring-up code
are retained only as historical records.

Read [Physical validation](STAGE5A_PHYSICAL_VALIDATION.md) for the owner report,
[Software Architecture](../SOFTWARE_ARCHITECTURE.md) for bus ownership, and
[README](../README.md) for the documentation map.
