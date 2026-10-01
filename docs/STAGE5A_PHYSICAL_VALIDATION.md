# Stage 5A standalone physical validation

**Result: OWNER-REPORTED PHYSICAL FUNCTIONAL PASS.**

- Validation date: **2026-10-02** (owner report; Asia/Dhaka).
- Validated executable: `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.
- Feature branch: `codex/nodev1-stage5a-hardening-20261001`.
- Scope: supervised standalone Node V1 operation with PIKU 2.1 RF peer testing.
- Attribution: the project owner performed the physical tests and supplied these
  observations. Codex recorded the report and verified software; Codex did not
  perform the hardware tests or acquire instrumented measurements.

## Reported observations

| Area | Owner-reported PASS observation |
|---|---|
| Startup and sensing | ESP32-S3 boots; TFT, DHT22, MQ-2 and flame monitoring operate |
| Web interface | Embedded dashboard remains accessible; environmental telemetry and alarm/status presentation operate |
| STA networking | Node joins STA Wi-Fi; TFT shows actual connected SSID and current STA IPv4; that IP opens the dashboard |
| Separate SoftAP | Remains active; TFT shows AP identity and AP IP independently |
| STA failure/recovery | Loss and recovery exercised; disconnected/stale STA address is not intentionally presented as live; reconnection restores current state/IP |
| Candidate/LKG | Candidate/last-known-good behavior exercised during the owner's intensive supervised tests; no per-case timing or statistical record supplied |
| Local radio | Node V1 nRF hardware becomes `READY` |
| Peer presence | With PIKU powered, Node V1 sees peer `ONLINE`; PIKU dashboard reports Node V1 seen/online |
| Reboot/reacquisition | PIKU reboot followed by automatic peer rediscovery; relationship restores without reflashing |
| Coexistence | TFT, sensors, STA, SoftAP, embedded dashboard and nRF peer link operate together without an observed functional regression during those tests |

The candidate/LKG report is qualitative. The source establishes confirmation,
persistence and fallback policy; the report does not independently establish
every authentication, timeout, storage-fault or legacy-upgrade case. See
[Communication Architecture](COMMUNICATION_ARCHITECTURE.md) for implementation.

## Initial RF failure: defective PIKU jumper wires

The owner traced the original end-to-end RF failure to **two defective nRF jumper
wires on PIKU 2.1 Rev A**. After replacing those wires, Node V1 and PIKU each
reported the peer online, and reboot/reacquisition succeeded.

This finding does not identify a Node V1 firmware defect or an RF protocol defect.
Stage 5A hardening alone did not repair the wiring. Its separate local-radio and
peer-state diagnostics helped distinguish local readiness from peer-link failure.

## Boundaries of the evidence

No measured RF latency, packet-loss percentage, maximum RF range, DHCP timing,
reconnection latency distribution, reliability percentage, mean time between
failures, long-duration reliability or rail transient behavior was established
by this report. The result is supervised functional validation, not industrial
qualification or a numerical reliability claim.

No final coordinator Manual robot-driving validation is claimed. Stage 5B
coordinator integration and the combined four-page CPS dashboard remain future.

The current physical interface is [Hardware and Pin Map](HARDWARE_INTERFACE_AND_PINMAP.md).
The [Testing Overview](TESTING_AND_VALIDATION.md) separates this report from
software verification and historical instrument observations.
