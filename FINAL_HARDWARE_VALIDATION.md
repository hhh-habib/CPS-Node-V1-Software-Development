# HISTORICAL PRE-nRF HARDWARE VALIDATION

**This is an earlier SG90/HC-SR04 hardware revision, not the current Stage 5A
configuration or its physical release test.** SG90 and HC-SR04 are now retired;
GPIO14/15 belong to nRF CE/CSN and GPIO16 is free/reserved.

The current authoritative interface is
[Hardware Interface and Pin Map](docs/HARDWARE_INTERFACE_AND_PINMAP.md).
The current release evidence is
[Stage 5A Physical Validation](docs/STAGE5A_PHYSICAL_VALIDATION.md), reporting
owner-supervised functional PASS on 2026-10-02 for executable `8f693994`.

The original validation, measurements, migration rules and future goals below
are preserved as historical evidence. References below to “current,” “final,”
“authoritative,” or “frozen” apply to that earlier revision only. They do not
override the current interface or restore the retired devices.

---

# CPS Node V1 — Final Hardware Validation & Pin Map

## Project
**ESP32-S3 Based Wireless Environmental Telemetry and Command System**

## Status
**Hardware integration validated successfully.**

The complete prototype has been powered and tested together. The ESP32-S3, display, environmental sensors, ultrasonic sensor, servo, battery power architecture, serial monitoring, flash, PSRAM, and Wi-Fi have all been verified as operational.

---

## 1. Main Controller

**ESP32-S3 N16R8**

Verified on the physical board:
- ESP32-S3 detected correctly
- 2 CPU cores
- 240 MHz CPU
- 16 MB Flash
- 8 MB PSRAM
- Wi-Fi operational
- BLE capability present
- USB-to-serial COM interface operational
- Stable runtime

### Verified PlatformIO memory configuration

```ini
board_upload.flash_size = 16MB
board_build.flash_size = 16MB
board_build.partitions = default_16MB.csv
board_build.arduino.memory_type = qio_opi

build_flags =
    -DBOARD_HAS_PSRAM
```

**Important:** `qio_opi` is part of the verified 8 MB PSRAM configuration. Do not remove it without re-validating the board.

---

## 2. Final Tested GPIO Map

| Function | ESP32-S3 GPIO | Status |
|---|---:|---|
| MQ-2 analog output | GPIO4 | VERIFIED |
| DHT22 data | GPIO5 | VERIFIED |
| Flame sensor DO | GPIO6 | VERIFIED |
| Free / future reserve | GPIO7 | FREE |
| ST7735S RST | GPIO8 | VERIFIED |
| ST7735S D/C | GPIO9 | VERIFIED |
| ST7735S CS | GPIO10 | VERIFIED |
| ST7735S DIN / MOSI | GPIO11 | VERIFIED |
| ST7735S CLK / SCK | GPIO12 | VERIFIED |
| SPI MISO / future reserve | GPIO13 | RESERVED |
| HC-SR04 TRIG | GPIO14 | VERIFIED |
| HC-SR04 ECHO | GPIO15 | VERIFIED |
| SG90 signal | GPIO16 | VERIFIED |
| Future I2C SDA | GPIO17 | RESERVED |
| Future I2C SCL | GPIO18 | RESERVED |
| Native USB D- | GPIO19 | RESERVED |
| Native USB D+ | GPIO20 | RESERVED |
| Future camera/general expansion | GPIO21 | RESERVED |
| Future STM32 UART TX | GPIO1 | RESERVED |
| Future STM32 UART RX | GPIO2 | RESERVED |

### Avoid / do not use in the current design

- GPIO0 — boot/strapping
- GPIO3 — strapping
- GPIO35, GPIO36, GPIO37 — reserved by the N16R8 Octal-PSRAM configuration
- GPIO45, GPIO46 — strapping

### Keep unassigned until future PIKU V2.1 hardware is selected

- GPIO38
- GPIO39
- GPIO40
- GPIO41
- GPIO42
- GPIO47
- GPIO48

These remain available for future camera, audio, edge-AI, or other peripherals. Do not permanently assign them until the exact hardware is selected.

---

## 3. ST7735S Display

**Display:** 1.8-inch ST7735S TFT, 128 × 160

### Final wiring

| TFT Pin | Connection |
|---|---|
| RST | GPIO8 |
| CS | GPIO10 |
| D/C | GPIO9 |
| DIN / MOSI | GPIO11 |
| CLK / SCK | GPIO12 |
| VCC | 5 V |
| BL | 3.3 V |
| GND | Common GND |

### Verified settings

```cpp
tft.initR(INITR_BLACKTAB);
tft.setRotation(3);
```

Important observations:
- TFT communication works.
- With VCC at 3.3 V the panel was extremely dim.
- Final working configuration is **VCC = 5 V, BL = 3.3 V**.
- Physical orientation is correct at **rotation 3**.

---

## 4. SG90 Servo

**Signal GPIO:** GPIO16

### Final verified calibration

| Physical Direction | Pulse Width |
|---|---:|
| LEFT | 700 us |
| FRONT | 1500 us |
| RIGHT | 2300 us |

Known-good direct control method:

```cpp
void servoPulse(int pulseUs)
{
    for (int i = 0; i < 60; i++)
    {
        digitalWrite(SERVO_PIN, HIGH);
        delayMicroseconds(pulseUs);

        digitalWrite(SERVO_PIN, LOW);
        delayMicroseconds(20000 - pulseUs);
    }
}
```

Verified behavior:

```text
LEFT -> FRONT -> RIGHT -> FRONT
```

The production system should later support a smooth left-right patrol scan using gradual pulse changes.

---

## 5. HC-SR04

| HC-SR04 Pin | Connection |
|---|---|
| VCC | 5 V |
| GND | Common GND |
| TRIG | GPIO14 |
| ECHO | GPIO15 through divider |

Current prototype ECHO divider:

```text
HC-SR04 ECHO
     |
    47k
     |
     +------> GPIO15
     |
   100k
     |
    GND
```

Directional distance measurement has been verified together with the SG90.

---

## 6. MQ-2

| MQ-2 Pin | Connection |
|---|---|
| VCC | 5 V |
| GND | Common GND |
| AO | GPIO4 through divider |

Current prototype divider:

```text
MQ-2 AO
   |
  47k
   |
   +------> GPIO4
   |
 100k
   |
  GND
```

The current prototype reports **raw ADC values**, not calibrated ppm.

For a future custom PIKU PCB, review the analog scaling and optimize it specifically for the ESP32-S3 ADC range.

---

## 7. DHT22

| DHT22 Pin | Connection |
|---|---|
| VCC | 3.3 V |
| DATA | GPIO5 |
| GND | Common GND |

Temperature and humidity readings are verified.

---

## 8. Flame Sensor

The current flame sensor uses a digital output only.

| Flame Pin | Connection |
|---|---|
| VCC | 3.3 V |
| DO | GPIO6 |
| GND | Common GND |

Flame status is verified.

---

## 9. Power Architecture

Hardware:
- 2 × 3.7 V 18650 cells
- 2S battery holder
- 2S 8.4 V charging module
- Main switch
- LM2596 buck converter

Verified LM2596 output: **approximately 5.08 V**

### 5 V rail

```text
LM2596 5 V
├── ESP32-S3 5V
├── MQ-2 VCC
├── HC-SR04 VCC
├── SG90 VCC
└── ST7735S VCC
```

### 3.3 V rail

```text
ESP32-S3 3V3
├── DHT22 VCC
├── Flame sensor VCC
└── ST7735S BL
```

**All modules share common ground.**

---

## 10. Fully Validated Hardware Stack

```text
ESP32-S3 N16R8
│
├── MQ-2
├── DHT22
├── Flame Sensor
├── ST7735S 1.8-inch TFT
├── SG90
└── HC-SR04
```

Validated together:
- Power architecture
- ESP32-S3 operation
- 16 MB Flash
- 8 MB PSRAM
- Wi-Fi
- Serial communication
- TFT graphics and orientation
- DHT22 temperature/humidity
- MQ-2 raw ADC telemetry
- Flame detection
- SG90 movement
- HC-SR04 distance
- Directional ultrasonic scanning
- Full integrated operation

---

## 11. Software Migration Rules

This document is the **authoritative physical baseline** for CPS Node V1.

Coding agents must:
1. Use this GPIO map.
2. Preserve the verified N16R8 PlatformIO memory configuration.
3. Preserve the verified TFT power/orientation configuration.
4. Preserve the verified SG90 calibration.
5. Preserve HC-SR04 and MQ-2 voltage-divider requirements.
6. Avoid reusing reserved pins without explicit architectural review.
7. Avoid restoring old PIKU V2.0.1 motor/navigation pin assignments.
8. Treat PIKU V2.0.1 as a software-reference architecture, not as the final Node V1 architecture.

---

## 12. Immediate Production Firmware Goal

Implement:
- DHT22 temperature/humidity telemetry
- MQ-2 gas telemetry
- Flame status
- HC-SR04 distance sensing
- SG90 directional scanning
- Smooth left-right patrol scanning
- ST7735S local display
- ESP32-S3 embedded web server
- Wi-Fi telemetry
- Browser dashboard
- Remote SCAN command
- LEFT / FRONT / RIGHT sensor-head commands
- RSSI
- Uptime
- Free heap
- Free PSRAM
- Sensor validity/status
- Extensible node identification

---

## 13. Future PIKU V2.1 Compatibility

Future additions may include:
- STM32 real-time controller
- Camera
- Edge AI / TinyML
- Speaker / voice relay
- Audio subsystem
- Additional I2C sensors
- Power monitoring
- Multi-node CPS communication
- Unified dashboard for fixed CPS nodes and mobile PIKU robots

Do **not** implement those future features in the current Node V1 MVP unless explicitly requested.

---

## Final Engineering State

**Hardware baseline: FROZEN AND VALIDATED**

Any future hardware change should be documented and revalidated before it becomes part of the authoritative architecture.
