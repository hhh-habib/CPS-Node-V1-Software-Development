# Testing and validation

Stage 5A freezes executable `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.
Documentation finalization does not change that executable source.

## Three evidence levels

| Level | What this release establishes | Limits |
|---|---|---|
| Software/source verification | Production build, 22 automated contracts, embedded JavaScript parse, documentation/scope/diff checks | Tests inspect source and parse JS; they do not execute ESP32 drivers or simulate physical RF/NVS faults |
| Owner-supervised physical functional validation | Owner reports boot, sensing, TFT, dashboard, STA/SoftAP recovery, candidate/LKG exercise, radio READY, mutual peer visibility and reboot reacquisition | Qualitative observations attributed to owner; no Codex hardware test |
| Instrumented measurements | No new performance or electrical measurement dataset supplied for this release | No numerical latency, loss, range, long-duration reliability or rail-transient conclusion |

The detailed owner report and the two-defective-PIKU-jumper finding are in
[Stage 5A Physical Validation](STAGE5A_PHYSICAL_VALIDATION.md). The earlier
[hardware baseline](../FINAL_HARDWARE_VALIDATION.md) retains its historical
approximately 5.08 V buck observation; that is not a Stage 5A rail transient test.
Old browser application timing descriptions or planned experiments are not
evidence of measured Stage 5A RF performance.

## Reproduce the software checks

Run from the software repository, without uploading hardware:

```powershell
pio run -e esp32-s3-n16r8
python -B -m unittest discover -s tests -v
git diff --check
```

The test suite parses the entire embedded `DASHBOARD_JS` from
`src/WebDashboardAssets.cpp` with installed Deno (`new Function(...)`) or Node
(`--check`). A skipped parser check is not a PASS; this release used Deno and
the 22 tests passed with no skips. It also compares the RF contract against the
read-only Coordinator Integration source when that sibling is available.

Finalization build on 2026-10-02: **PASS**, RAM **48,480 / 327,680 bytes (14.8%)**,
application flash **867,865 / 6,553,600 bytes (13.2%)**, exactly matching the
validated Stage 5A linker accounting. These are static build figures, not runtime
heap/PSRAM measurements. The generic board banner names N8/no PSRAM; explicit
N16R8 flash/qio_opi/PSRAM overrides in frozen `platformio.ini` remain unchanged.

The [2026-10-01 hardening software record](STAGE5A_STANDALONE_HARDENING_SOFTWARE_VERIFICATION.md)
retains the migration/build history. Its then-unverified physical status is
superseded by the dated owner report, not retroactively changed into a test.

## Release integrity checks

The release procedure checks that the documentation commit changes Markdown only
relative to the validated executable. `src/`, `include/`, `platformio.ini`,
embedded dashboard assets and tests must be identical. Local workspace guidance,
editor changes and unrelated files are excluded. Documentation links, route/field
names, pin constants, historical notices and secret-value exclusion are reviewed.

Before merging, local and fetched remote `main` must still be the original
`72714e76f77bbf98ad67be4f273d75a8628b76fd` baseline. A non-fast-forward merge
preserves both migration and hardening commits. The annotated release tag is
`nodev1-stage5a-standalone-physical-validated-20261002`; after push, fetched main
and the peeled remote tag must match the merged release commit. Sibling project
file hashes and Git states are compared with their pre-work snapshots.

## Measurements still unestablished

Measured RF latency, packet loss, maximum range, reconnection timing distributions,
exact DHCP timing, long-duration reliability, supply ripple/current draw and rail
transients are not established for this release. Configuration intervals and
RSSI-derived UI percentages are not performance measurements or success rates.
