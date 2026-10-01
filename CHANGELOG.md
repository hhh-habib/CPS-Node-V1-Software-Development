# Changelog

## Stage 5A standalone physical validation — 2026-10-02

- Owner-reported supervised functional PASS for executable
  `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`: sensing, TFT, embedded dashboard,
  STA/SoftAP, candidate/LKG exercise, RF peer visibility and reboot reacquisition.
- Original RF failure traced by owner to two defective nRF jumper wires on PIKU
  2.1 Rev A. Replacement restored mutual visibility; software alone did not fix it.
- Current entrypoint, explanations, architecture, API, hardware/power and validation
  documents synchronized. Historical pre-nRF evidence retained with status notices.
- Executable source frozen; final build retains 48,480 bytes RAM and 867,865 bytes
  application flash. No new latency, loss, range or reliability measurement claim.
- Release tag: `nodev1-stage5a-standalone-physical-validated-20261002`.

## Stage 5A hardening — 2026-10-01

- Bounded nRF initialization recovery and runtime checks; local READY/ERROR
  separate from peer freshness and heartbeat history; bounded receive work.
- TFT environment/network pages show live STA SSID/IP and separate SoftAP details,
  with alarm priority and cached changed-field redraws.
- Candidate/LKG Wi-Fi confirmation, checked persistence, fallback, and explicit
  Disconnect versus Forget policy.
- Network/radio/HTTP service surrounds existing slower DHT work; safety remains
  centralized. Existing packet layout, routes, pins and sensing semantics retained.
- Production build, 22 source contracts and embedded JS parse passed before owner
  physical testing. Hardening commit: `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.

## nRF migration

- SG90/HC-SR04 and radar/head commands retired from production.
- GPIO14/15 repurposed to nRF CE/CSN; GPIO16 released/reserved.
- `RadioManager` and `RadioTypes` introduced with shared TFT+nRF hardware SPI,
  checked packet layout and hardware/peer diagnostics.
- Migration checkpoint: `1dbbaba20d074598492d59f8d1ec5b1987184e86`.
  The upgrade record describes the earlier September 8 reformation; the checkpoint
  preserves its migrated tree before Stage 5A hardening.

## Historical baseline

- Fixed ESP32-S3 environmental node with DHT22, MQ-2, flame, TFT, Wi-Fi and browser
  telemetry, derived from selected PIKU software concepts without robot locomotion.
- Earlier SG90 + HC-SR04 directional/radar experiment and its validation, migration
  rationale and paper-oriented software analysis retained as historical evidence.
- Original main: `72714e76f77bbf98ad67be4f273d75a8628b76fd`.

Next: Physical Development documentation synchronization, then Stage 5B Coordinator
Integration, then the combined CPS dashboard. None is part of this release.
