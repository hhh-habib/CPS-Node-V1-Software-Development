# Migration status — Stage 5A complete

The original specification below preserves the PIKU-derived migration rationale
and earlier SG90/HC-SR04 requirements. It is historical, not the current firmware
or pin-map authority; all older “current,” command and scanning descriptions
below refer to that original scope.

| Progression | Current status |
|---|---|
| Environmental node with SG90/HC-SR04 directional experiment | Historical implementation/validation retained |
| nRF migration | Complete; servo/ultrasonic/head APIs retired; GPIO14/15 CE/CSN and GPIO16 free/reserved; checkpoint `1dbbaba20d074598492d59f8d1ec5b1987184e86` |
| Stage 5A hardening | Frozen executable `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`; bounded radio recovery, live network display, candidate/LKG Wi-Fi and communication-responsive scheduling |
| Physical functional validation | Owner-reported supervised PASS on 2026-10-02; not a Codex hardware test |
| Coordinator integration | Stage 5B future work; no final Manual robot driving or `/cps` in standalone |

The initial RF failure was traced by the owner to two defective PIKU nRF jumper
wires; replacing them restored mutual peer visibility and reboot reacquisition.
It was not identified as a Node V1 firmware/protocol defect.

Use [README](README.md), [Software Architecture](SOFTWARE_ARCHITECTURE.md),
[Current Interface](docs/HARDWARE_INTERFACE_AND_PINMAP.md),
[nRF Upgrade](docs/NODE_V1_NRF24_UPGRADE.md), and
[Physical Validation](docs/STAGE5A_PHYSICAL_VALIDATION.md) for the released system.
The migration rationale beneath this notice is retained unchanged.

---

# ESP32-S3 Wireless Environmental Telemetry and Command System

## Firmware Migration and Development Specification

### 1. Purpose of This Document

This document defines the migration requirements for converting selected firmware components from the existing **PIKU V2.0.1** codebase into a new standalone project:

**ESP32-S3 Based Wireless Environmental Telemetry and Command System**

The existing PIKU V2.0.1 source code is provided as a **reference implementation and reusable software foundation**. It must not be treated as the final architecture of the new system.

The new project is a standalone wireless cyber-physical sensing and telemetry node based on the **ESP32-S3 N16R8**.

---

## 2. Migration Objective

The objective is to preserve and refactor useful software-engineering elements from PIKU V2.0.1 while removing all functionality related specifically to robot locomotion and autonomous navigation.

The new firmware should provide:

* Environmental sensing
* Directional ultrasonic sensing
* Local TFT visualization
* Embedded Wi-Fi web server
* Browser-based monitoring dashboard
* Wireless telemetry
* Remote command handling
* Safety and alarm monitoring
* System-health telemetry
* Modular architecture for future CPS expansion

The final firmware must be designed as an independent system rather than a reduced copy of the PIKU robot firmware.

---

# 3. Target Hardware

## Main Controller

* ESP32-S3 N16R8
* 16 MB Flash
* 8 MB PSRAM

## Current Sensors and Peripherals

* DHT22 temperature and humidity sensor
* MQ-2 gas/smoke sensor
* Flame sensor module
* HC-SR04 ultrasonic distance sensor
* SG90 servo motor
* 1.8-inch ST7735S TFT LCD
* Resolution: 128 × 160 pixels
* Optional active buzzer

## Power Hardware

* Two 3.7 V 18650 lithium-ion cells
* 2-cell battery holder
* LM2596 buck converter
* Main power switch
* 2S 8.4 V charging module

Power-system implementation is handled separately from this firmware migration.

---

# 4. Source Firmware

The source files in this project originate from the working **PIKU V2.0.1 firmware**.

The following architectural concepts may be reused where appropriate:

* Sensor management
* Ultrasonic ranging
* Servo scanning
* Embedded web server
* Wi-Fi communication
* Dashboard publishing
* Web dashboard assets
* Safety monitoring
* Alarm handling
* TFT display abstraction
* Modular C++ class architecture
* Non-blocking timing patterns
* Telemetry generation

The existing implementation should be studied before major changes are made.

---

# 5. Important Migration Condition

The copied source tree has intentionally been cleaned of several robot-specific modules.

Therefore, some remaining files currently contain references to headers/classes that no longer exist.

This is expected.

Examples include references to:

* `MotorController`
* `DriveCommandHandler`
* `NavigationManager`
* `RobotConfig`

Do **not** restore the removed drivetrain/navigation modules merely to make the old firmware compile.

Instead, remove obsolete dependencies and migrate any genuinely reusable configuration values into new node-specific configuration structures.

---

# 6. Components Intentionally Removed

The following PIKU V2.0.1 subsystems are not part of this project:

* Motor control
* L298N drivetrain logic
* Left/right wheel control
* Drive-command processing
* Autonomous navigation
* Robot movement state
* Forward/reverse/turn commands
* Motor PWM configuration
* Navigation-specific obstacle avoidance
* Robot-specific status logic

Any references to these functions in the copied source must be removed or refactored.

---

# 7. Components to Preserve and Refactor

The following modules should be treated as reusable reference implementations.

## SensorManager

Preserve the concept of centralized sensor acquisition.

Adapt it for:

* DHT22
* MQ-2
* Flame sensor
* HC-SR04

Remove:

* IR obstacle sensor support unless explicitly required later
* Robot-specific dependencies
* Movement-related sensor state

Keep sensor acquisition non-blocking wherever practical.

---

## ServoScanner

Preserve and adapt the servo-scanning architecture.

The SG90 will rotate the HC-SR04 to obtain directional distance measurements.

Initial scan positions should support:

* Left
* Front
* Right

Exact physical angles will be calibrated after hardware assembly.

The architecture should allow future scan patterns without major restructuring.

---

## SafetyManager

Preserve useful threshold, debounce, persistence, and alarm concepts.

Refactor it into a node-oriented safety component if appropriate.

Possible responsibilities:

* Gas warning
* Gas critical condition
* Flame detection
* High-temperature warning
* Near-object warning
* Sensor fault indication

Remove all functions related to blocking robot movement.

A future rename such as `SafetyMonitor` or `AlertManager` is acceptable if it improves architectural clarity.

---

## DisplayManager

Preserve the display abstraction concept but do **not** preserve the old display implementation blindly.

The new display is:

**ST7735S 1.8-inch TFT, 128 × 160**

The previous PIKU display implementation targeted different hardware/resolution.

The new display interface should be designed specifically for the smaller ST7735S screen.

Suggested local information:

* Node name/status
* Temperature
* Humidity
* Gas state/value
* Flame state
* Distance
* Scan direction
* Wi-Fi status
* RSSI
* Safety state

Multiple display pages may be used if required.

---

## DashboardPublisher

Preserve the telemetry publishing concept.

Refactor all payloads so they represent a standalone CPS sensing node rather than a robot.

Remove fields related to:

* Motor status
* Navigation
* Drive mode
* Movement direction
* Robot motion

Add or retain fields such as:

* Temperature
* Humidity
* Gas raw/filtered value
* Gas state
* Flame state
* Ultrasonic distance
* Scan direction
* Left/front/right distance
* Safety state
* Alarm reason
* Wi-Fi RSSI
* Uptime
* Free memory
* Node status

---

## WebDashboard

Preserve the embedded browser-dashboard architecture where practical.

The ESP32-S3 should act as the embedded web server.

The browser interface should communicate with the ESP32-S3 over Wi-Fi and provide both monitoring and command capability.

The dashboard should be redesigned around a stationary/portable CPS node rather than a mobile robot.

---

## WebDashboardAssets

Existing HTML, CSS, and JavaScript may be reused selectively.

Do not preserve robot-specific interface sections merely for compatibility.

The new interface should prioritize:

1. Environmental status
2. Directional sensing
3. Safety/alarm state
4. Communication/system status
5. Remote node commands

---

## BuzzerManager

Retain only if a buzzer is physically included.

Possible functions:

* Critical gas alarm
* Flame alarm
* System alert
* Manual buzzer test from dashboard

Avoid unnecessary continuous alarm behavior.

---

# 8. Main Application Refactor

The existing `main.cpp` is expected to contain substantial PIKU V2.0.1 robot-specific logic.

It should not be patched incrementally until it resembles the new system.

Instead, use the existing file as a behavioral reference and restructure the application around the new node architecture.

Suggested high-level runtime:

```text
Boot
  |
  +--> Initialize hardware
  |
  +--> Initialize sensors
  |
  +--> Initialize TFT
  |
  +--> Initialize Wi-Fi
  |
  +--> Start embedded web server
  |
  +--> Initialize telemetry/safety systems
  |
  +--> Main non-blocking execution loop
          |
          +--> Update sensors
          +--> Update ultrasonic scanner
          +--> Evaluate safety state
          +--> Update TFT
          +--> Update telemetry
          +--> Process dashboard commands
          +--> Maintain network services
```

Avoid long blocking delays wherever possible.

---

# 9. New Configuration Architecture

The old `RobotConfig.h` was intentionally removed.

Create a new configuration structure suitable for the CPS node.

Suggested name:

`NodeConfig.h`

It may contain:

* Sensor update intervals
* MQ-2 warm-up timing
* Gas warning thresholds
* Temperature thresholds
* Ultrasonic timing
* Servo scan angles
* Servo settling delays
* TFT update interval
* Dashboard telemetry interval
* Wi-Fi parameters
* Node identification
* Alarm timing
* System monitoring intervals

Do not copy robot-motion constants into the new configuration.

---

# 10. GPIO Migration Requirement

Do **not** reuse the old ESP32 DevKit V1 GPIO assignments automatically.

The target controller is now:

**ESP32-S3 N16R8**

A dedicated ESP32-S3 GPIO map will be provided separately.

Until the hardware pin allocation is finalized:

* Do not hard-code speculative pin assignments.
* Keep all hardware pins centralized in `PinConfig.h`.
* Avoid scattering GPIO numbers through implementation files.

Future GPIO planning must reserve suitable resources for:

* Camera
* STM32 communication
* Audio subsystem
* Additional I2C/SPI peripherals
* Future CPS expansion

---

# 11. PlatformIO Migration

The supplied `platformio.ini` originates from the ESP32 DevKit V1 project.

It currently serves as a dependency reference.

The PlatformIO environment must be updated for the actual ESP32-S3 development board.

Review and retain only required libraries.

Current relevant libraries may include:

* ESP32Servo
* DHT sensor library
* Adafruit GFX Library
* Adafruit ST7735/ST7789 Library

Remove dependencies that become unnecessary.

Board configuration must eventually support the ESP32-S3 N16R8 memory configuration appropriately.

Do not assume the old:

`esp32doit-devkit-v1`

target remains valid.

---

# 12. Communication Architecture

The system should operate as an embedded digital telemetry and command platform.

Conceptual communication flow:

```text
Physical Environment
        |
        v
Sensors
        |
        v
ESP32-S3
        |
        +---- Local TFT Display
        |
        +---- Safety / Alarm Processing
        |
        v
Embedded Wi-Fi Server
        |
        v
Wireless Network
        |
        v
Browser Dashboard
```

Communication must support both directions.

### Node to Dashboard

Examples:

* Sensor telemetry
* Safety status
* Distance measurements
* Scan results
* Connection status
* System health

### Dashboard to Node

Examples:

* Start directional scan
* Move sensor head left/front/right
* Buzzer test
* Reset selected warnings
* Request status/update

The command system should remain extensible.

---

# 13. Directional Ultrasonic Scanning

The HC-SR04 mounted on the SG90 will act as a simple directional perception subsystem.

The purpose is not radar emulation.

It is an **ultrasonic directional environmental scan**.

Initial measurements:

* Left distance
* Front distance
* Right distance

The results should be available to:

* TFT
* Web dashboard
* Telemetry payload
* Safety logic

The implementation should distinguish between:

* Valid distance
* No echo / clear range
* Sensor fault

where practical.

---

# 14. Local Display Requirements

The TFT provides a local interface independent of the remote browser dashboard.

The display should prioritize clarity over excessive graphics.

Possible screens:

### Environment

* Temperature
* Humidity
* Gas
* Flame

### Distance Scan

* Left
* Front
* Right

### System

* Wi-Fi state
* RSSI
* IP address
* Uptime
* Node status

### Alert

Critical conditions should temporarily override normal screens if necessary.

---

# 15. System Health Telemetry

Where possible without additional hardware, expose:

* Uptime
* Wi-Fi RSSI
* IP address
* Free heap
* Connection state
* Sensor validity
* MQ-2 warm-up status
* Last telemetry update
* Node operational state

These values are useful for future multi-node CPS monitoring.

---

# 16. Future Expansion Requirements

The architecture must remain extensible for later integration with the wider research platform.

Do not implement these features now unless explicitly requested.

Future modules may include:

## Vision

* Camera
* Live video
* Image acquisition
* Edge vision

## Edge Intelligence

* TinyML
* Classification
* Anomaly detection
* Lightweight inference

## Audio

* Microphone
* Speaker
* Remote voice relay
* Audio alerts

## Real-Time Controller Interface

* STM32 communication
* UART or other suitable link
* Command/telemetry exchange

## Multi-Node CPS Networking

Future versions may include several fixed sensing nodes and mobile robotic nodes communicating with a unified dashboard.

The architecture should therefore avoid assumptions that only one node can ever exist.

Future telemetry should be capable of supporting identifiers such as:

* Node ID
* Node name
* Node type
* Node status

---

# 17. Development Priorities

The immediate project must remain intentionally limited.

Priority order:

1. Stable ESP32-S3 firmware
2. Reliable sensor acquisition
3. Wi-Fi connectivity
4. Embedded dashboard
5. Telemetry
6. Remote commands
7. ST7735S visualization
8. Directional ultrasonic scanning
9. Safety monitoring
10. Code cleanup and documentation

Camera, AI, audio, STM32 integration, and advanced distributed networking are outside the current implementation scope.

---

# 18. Software Engineering Requirements

Maintain:

* Modular C++ structure
* Clear separation of responsibilities
* Centralized configuration
* Centralized GPIO mapping
* Non-blocking runtime where practical
* Explicit sensor validity
* Defensive error handling
* Readable telemetry structures
* Minimal unnecessary global state
* Clear documentation of hardware assumptions

Avoid:

* Large monolithic `main.cpp`
* Duplicate sensor reads across modules
* Hard-coded GPIO numbers
* Long blocking delays
* Robot-specific terminology
* Dead code retained from PIKU
* Unused dependencies
* Premature implementation of future features

---

# 19. Migration Philosophy

The objective is **not** to maximize reuse by retaining every old line of code.

The objective is to maximize reuse of **proven engineering concepts** while producing a clean system appropriate for the new hardware and purpose.

Prefer:

> reuse → understand → refactor → validate

over:

> copy → patch → accumulate legacy code

PIKU V2.0.1 should be treated as the proven predecessor/reference architecture.

The new ESP32-S3 system should become a clean standalone generation of that engineering work.

---

# 20. Current Development State

At the start of migration:

* Hardware architecture has been selected.
* ESP32-S3 N16R8 is the target MCU.
* Source/reference modules from PIKU V2.0.1 have been copied.
* Motor, drivetrain, and navigation source files have intentionally been removed.
* The existing project is **not expected to compile before migration** because some retained modules still reference removed PIKU-specific dependencies.
* Final ESP32-S3 GPIO allocation is pending.
* Firmware modification should begin only after the hardware map and immediate feature scope are confirmed.

---

# 21. Instructions to the Coding Agent

Before modifying the project:

1. Inspect the complete provided source tree.
2. Understand the existing module relationships and runtime architecture.
3. Identify all remaining dependencies on removed robot-specific code.
4. Identify reusable logic before rewriting it.
5. Do not restore removed drivetrain/navigation classes.
6. Propose the migration plan before performing large architectural changes.
7. Preserve known-good behavior where it remains applicable.
8. Replace `RobotConfig` with a node-specific configuration architecture.
9. Do not invent the final GPIO map.
10. Do not implement camera, AI, audio, STM32, or multi-node networking unless explicitly instructed.
11. Keep the project buildable at each major migration stage once the target hardware configuration is supplied.
12. Document significant architectural changes.

The final result should be a clean, maintainable, extensible ESP32-S3 firmware foundation for the **Wireless Environmental Telemetry and Command System**.
