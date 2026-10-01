# Stage 5A documentation consistency review

Review date: 2026-10-02. Scope: standalone software repository documentation;
frozen executable `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.

## Current versus historical occurrences

Documentation was searched for SG90, HC-SR04, RadarManager, ServoScanner, radar
scan/head commands, old GPIO14/15/16 roles, AP identity/address, networking model,
radio power wording and removed API references. Classification uses the document
status and local context, not deletion of every old term.

| Document/occurrence | Classification and action |
|---|---|
| README, explanation, architecture, communication and API | B: stale current statements corrected from frozen source; old hardware/API terms now explicitly describe retirement or compatibility `radar:false` |
| Current hardware/power interface | B: current GPIO4/5/6, 8/9/10, shared 11/12/13, CE/CSN 14/15, reserved 16; adapter input distinguished from bare-module power |
| Testing overview and dated physical report | Current evidence: source verification, owner functional report and unestablished measurements separated |
| `FINAL_HARDWARE_VALIDATION.md` | A: historical pre-nRF pin map, divider/power observations, SG90/HC-SR04 validation and old goals retained; prominent notice removes current authority |
| `MIGRATION_NOTES.md` | A: original migration rationale/requirements retained; current progression added above historical body |
| `docs/NODE_V1_NRF24_UPGRADE.md` | A: original migration and then-unverified checklist retained; completion/hardening/physical status added above original record |
| `docs/STAGE5A_STANDALONE_HARDENING_SOFTWARE_VERIFICATION.md` | A: dated 2026-10-01 software checkpoint retained; superseding owner report linked above original physical-unverified and pre-release statements |
| `docs/NODE_V1_SOFTWARE_AUDIT_FOR_PAPER.md` | A: paper/research analysis, older APIs/modules/AP identity and experiment recommendations retained under explicit historical notice; no new claims |
| `docs/bringup/FINAL_INTEGRATED_HARDWARE_TEST.cpp` | A: historical SG90/HC-SR04 bring-up evidence, referenced by historical hardware/software records; not compiled production source; unchanged |
| Changelog | A: old terms explain engineering progression; current release and future Stage 5B are explicitly separated |

## Current contracts checked

The current document set agrees on retired servo/ultrasonic functionality, pin
ownership, power rails, separate AP versus STA, live DHCP IP and unavailable
disconnected display, candidate confirmation/persistence/fallback, READY versus
peer freshness, received heartbeat diagnostics, exact API names, and future
coordinator scope. No periodic application heartbeat transmission or final
Manual robot-driving path is invented for the standalone loop.

Owner-reported mutual dashboard visibility is preserved as an observation;
source review does not invent a transmitting application path to explain it.
The original RF failure is attributed to two defective PIKU jumper wires.
Configured timing/radio settings, raw ADC counts and RSSI-derived percentages
are not promoted into measured performance.

## Readability and release review

README provides the quick entrypoint and documentation map. The explanation
walks through startup, normal work and failures. The architecture assigns real
files/managers and state ownership. Communication owns the detailed network/RF
flow; API owns exact routes/fields; hardware owns the current physical interface;
physical validation owns the dated owner observations. Historical notices link
back to these current authorities without rewriting research history.

Local Markdown links and current source-path references are checked; historical
references to removed source remain in the clearly historical audit. Known
prototype password values are not added to documentation. The release staging
set contains intended Markdown only, excluding editor/local files and all
executable/test changes. See [Testing and Validation](TESTING_AND_VALIDATION.md)
for the software gates and release procedure.
