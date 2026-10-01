# Communication architecture ? Stage 5A standalone

CPS Node V1 has two independent communication roles: Wi-Fi serves its embedded
dashboard and JSON API; nRF24 listens for compatible PIKU peer packets and exposes
radio diagnostics. This describes frozen executable
`8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.

Standalone Stage 5A does **not** perform final coordinator Manual robot driving.
That belongs to Stage 5B. There is no standalone `/cps` route or combined dashboard.

## Wi-Fi interfaces and addresses

| Interface | Role | Address/presentation |
|---|---|---|
| STA (station) | Joins the configured router network | Live DHCP IPv4, actual connected SSID; TFT shows unavailable when disconnected |
| SoftAP (software access point) | Direct local access and provisioning | Separate configured identity, `192.168.10.1`; TFT/telemetry show AP state and address |
| mDNS (multicast DNS) | Optional name for the STA HTTP service | `http://node-v1.local/` only while usable STA and mDNS startup succeed |

The node uses `WIFI_AP_STA`. STA connection/recovery does not intentionally shut
down SoftAP. AP and STA serve the same port-80 server and embedded assets.
Use `http://<STA-IP>/` on the router LAN or the AP address after joining SoftAP.
Wi-Fi names and addresses shown at runtime are authoritative; passwords are not
reproduced in documentation.

STA reachability requires configured credentials, enabled reconnect,
`WL_CONNECTED` and nonzero `WiFi.localIP()`. While testing a candidate, the
actual association must also match its target SSID. Disconnected `staIp()` is
`0.0.0.0`, while TFT renders an unavailable message. SoftAP address comes from
`WiFi.softAPIP()`, not the router gateway. STA loss stops mDNS; recovery permits
a fresh start. Failed mDNS startup is retried at a configured 5 s interval.
Client mDNS support and network reachability are separate concerns.

Wi-Fi power save is disabled; configured SoftAP channel is 1, AP bandwidth 20 MHz
and requested transmit power 19.5 dBm. These are software settings, not measured
RF output, coexistence margin or range. A connected STA may affect the actual
shared Wi-Fi channel; the AP setting does not prove fixed simultaneous channels.

## Candidate and last-known-good (LKG) flow

```text
Connect request -> temporary candidate -> actual association + nonzero IP
                -> continuous confirmation -> checked NVS write -> saved LKG
Failure         -> cancel candidate -> restore prior LKG if available
No LKG          -> remain available through SoftAP for provisioning
```

| Step/event | Implemented behavior |
|---|---|
| Boot | Loads length-prefixed `node-wifi/lkg` Preferences record; accepts old `ssid`/`password` keys only when new record is absent; begins saved STA association if configured |
| Connect | Trims SSID; validates lengths; starts candidate without modifying saved LKG; empty password for the same LKG SSID reuses its saved password |
| Confirmation | Usable candidate connection held for configured 3000 ms; loss resets confirmation |
| Promotion | One `putString("lkg", record)` checked against full record length before changing LKG |
| Authentication failure | Disconnected candidate reporting `WL_CONNECT_FAILED` fails with `AUTH_FAILED` |
| Disconnected timeout | At configured 20000 ms since submission, fails with `NO_AP` or `CANDIDATE_TIMEOUT` |
| Save failure | `LKG_SAVE_FAILED`; prior LKG restored rather than claiming a saved candidate |
| Ordinary STA loss | Manager owns paced association attempts; configured 15000 ms retry interval |
| Disconnect | Cancels candidate; retains LKG; suppresses automatic retries until another Connect or reboot |
| Forget | Attempts to clear the Preferences namespace, clears in-memory LKG, disables retries; clear failure reports `FORGET_SAVE_FAILED` and HTTP 500 |

The candidate timeout is evaluated in the disconnected path, not a guarantee that
every candidate transaction finishes at 20 s. Confirmation establishes usable
association/IP, not internet access. Timing constants are policy, not measured
DHCP/reconnection latency. Old saved keys are accepted for upgrade but were not
retrospectively proven good; they remain available to older rollback firmware
until Forget erases the namespace. A failed Forget may leave data in storage.

`association_attempts` counts association attempts including boot/new candidates;
it is not a count of successful reconnections. `last_error` preserves reasons
for diagnosis. An asynchronous requested scan runs outside the routine loop scan
policy; repeated HTTP scan calls poll progress.

## HTTP and browser communication

`CommunicationManager` owns the Arduino `WebServer` on TCP port 80.
`WebDashboard` registers embedded root/CSS/JS routes. The browser polls telemetry
and can request ping, Wi-Fi scan, Connect, Disconnect and Forget.

| Method | Route | Purpose |
|---|---|---|
| GET | `/` | Embedded standalone dashboard |
| GET | `/dashboard.css` | Embedded CSS |
| GET | `/dashboard.js` | Embedded JavaScript |
| GET | `/api/telemetry` | JSON environment, alarms, Wi-Fi, radio, system, counters |
| GET | `/api/ping` | Application-level request/response timing support |
| GET | `/api/wifi/scan` | Start/poll asynchronous Wi-Fi scan |
| POST | `/api/wifi/connect` | Form-based candidate submission |
| POST | `/api/wifi/disconnect` | Stop STA without forgetting LKG |
| POST | `/api/wifi/forget` | Forget saved STA configuration |

HTTP 202 for Connect means accepted for an asynchronous attempt. Read later
telemetry to learn connection/candidate/LKG status. See [API](API.md) for exact
parameters, fields and errors. No radar/head-control API is current.

The assets are local and need no internet. The prototype API uses plaintext HTTP
and has no application authentication/TLS. Provision only on the intended local
network; no credentials are printed here. Ping/counters and browser link-test
statistics are application observations, not Wi-Fi BER, RF packet loss or
instrumented physical latency.

## nRF24 shared bus and contract

Display startup initializes the single hardware SPI bus; RF24 joins it.
GPIO11/12/13 are MOSI/SCK/MISO, TFT CS is GPIO10, nRF CE/CSN are GPIO14/15.
Independent selects and sequential library transactions provide software bus
ownership. See [Hardware Interface](HARDWARE_INTERFACE_AND_PINMAP.md).

| RF contract | Source setting |
|---|---|
| SPI speed | 4 MHz |
| RF channel / data rate | 76 / `RF24_250KBPS` |
| Address width / CRC / power setting | 5 bytes / 16-bit CRC / `RF24_PA_LOW` |
| Auto acknowledgement / retry delay,count | Enabled / 5,8 (RF24 settings) |
| Node receive / PIKU write address | `NV101` / `P21RA` |
| Payload | Dynamic RF payloads; application packet version 1, packed 12 bytes |
| Types / nodes | Heartbeat 1, Status 2, Command 3, Acknowledgement 4; NodeV1 1, Piku21RevA 2 |

`include/RadioTypes.h` defines the actual packet in order:
`protocolVersion`, `packetType`, `sourceNode`, `flags` (8-bit each),
`sequence` (16-bit), `alarmMask`, `reserved` (8-bit each), `uptimeMs` (32-bit).
Compile-time assertions enforce size and offsets. Contract tests compare the
current constants/enums/layout/settings against the read-only coordinator.
This is packet compatibility, not implemented coordinator driving.

## Readiness, freshness and recovery

Local `READY` requires initialized/detected hardware after checked rate, channel
and CRC setup and listener startup. Local `ERROR` means unavailable hardware or
configuration; it does not diagnose a particular bad wire.

Peer state changes only after a complete 12-byte version-1 packet with recognized
type. Only PIKU Heartbeat/Status packets refresh peer presence. `UNSEEN` means no
accepted peer evidence yet; `ONLINE` means initialized radio and peer age <=
configured 5000 ms; otherwise a previously seen peer is `STALE`.
Heartbeat-ever-seen and heartbeat age are separate diagnostics: status packets
can keep the peer ONLINE without a recent heartbeat.

Receive polling consumes at most four entries per update. Invalid dynamic lengths
flush RX and end that pass; invalid application packets increase diagnostic
counts and cannot establish peer freshness. `rx_packets` counts received payloads
before application validation and is not a valid-peer packet counter.

Failed initialization returns normally and allows one attempt per configured
5000 ms interval. Checked runtime chip/configuration health is sampled every
1000 ms; failure enters paced reacquisition. Other managers continue getting loop
turns, including HTTP around the synchronous DHT read. A persistent physical
wiring/supply fault still requires physical correction.

The standalone loop does not call the available `RadioManager::send()` helper
or periodically transmit application heartbeats. RF automatic acknowledgements
are distinct from application Heartbeat/Acknowledgement packet types.
Owner-reported mutual dashboard peer visibility is recorded as observed behavior,
without inventing an application transmit path.

## Physical finding and release boundaries

The owner reports local READY, mutual PIKU/Node visibility, peer ONLINE and
reboot/reacquisition after replacing two defective nRF jumper wires on PIKU
2.1 Rev A. The original failure was not identified as a Node firmware/protocol
defect, and hardening alone did not repair it. Coexistence functional PASS is
qualitative; latency, loss, range and long-duration reliability remain unmeasured.

Read [Physical Validation](STAGE5A_PHYSICAL_VALIDATION.md) and
[Testing and Validation](TESTING_AND_VALIDATION.md) for evidence levels.
