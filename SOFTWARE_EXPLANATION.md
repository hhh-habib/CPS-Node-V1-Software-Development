# How CPS Node V1 works

Stage 5A is the standalone environmental node release. It combines local sensing,
alarm evaluation, a TFT display, an embedded browser dashboard, and an nRF24 peer
listener. The owner reported physical functional PASS on 2026-10-02 for executable
commit `8f6939949cfb0ee3c0feb9319f0e6a2dd87de42b`.

## From power-on to useful information

Startup initializes sensors and alarm state, then the TFT and shared Serial
Peripheral Interface (SPI) bus. The radio joins that bus next. Wi-Fi, telemetry,
and the HTTP server start even if radio initialization fails.

The repeating flow is:

```text
Fast sensors -> safety -> network + radio -> telemetry + HTTP
            -> due DHT22 read
            -> fast sensors + safety -> network + radio + HTTP
            -> TFT -> occasional serial status -> yield -> repeat
```

This is a cooperative loop: each component gets a turn and returns. Communication
is serviced before and after the slower DHT22 library read. It cannot run during
that synchronous read; this scheduling reduces gaps without claiming hard real
time or measured latency.

## Sensing and alarms

`SensorManager` reads the MQ-2 and active-low flame input at a configured 100 ms
interval. MQ-2 gas/smoke information is raw 12-bit analog-to-digital converter
(ADC) counts and a rolling average of up to 16 samples, not calibrated ppm.
DHT22 temperature and humidity are attempted every 2.5 s. These intervals are
software settings, not measurements of achieved timing.

Each reading carries validity and age information. A failed DHT read marks that
quantity invalid and retains its last valid value; readers must check validity
alongside the number. The TFT marks retained invalid DHT readings with `*`.

`SafetyManager` is the shared alarm authority. It applies separate set/clear
thresholds and time qualification to flame, high gas, and high temperature.
The initial 60 s MQ-2 warm-up suppresses the gas alarm. Invalid temperature resets
qualification timers and preserves an already active temperature alarm. The
dashboard and TFT present this shared state rather than deciding their own alarms.
Exact defaults are in [Software Architecture](SOFTWARE_ARCHITECTURE.md).

## Telemetry and the TFT

Telemetry gives readings, alarm causes, network state, radio state, counters,
and system information to the browser as JavaScript Object Notation (JSON).
The logical sequence advances at a configured 250 ms interval; JSON is assembled
from current manager state when HTTP requests arrive. It is not a stored,
immutable sensor frame.

The TFT alternates its environment and network pages every configured 5 s,
refreshing changed fields at a 400 ms interval. It shows local radio health and
peer state separately. The network page shows the actual connected Wi-Fi name
and current STA IPv4 address, alongside the separate AP identity and address.
An alarm overrides both pages until the shared alarm clears. Page transitions
and alarm changes can redraw the full screen; routine fields use partial redraws.

## Two ways to open the dashboard

Station mode (STA) joins a router and gets an address through Dynamic Host
Configuration Protocol (DHCP). Use `http://<STA-IP>/` with the live address on
the TFT. When multicast DNS (mDNS) is active and supported by the client network,
`http://node-v1.local/` provides another route.

The software access point (SoftAP) is the node's own Wi-Fi network. Join the
identity shown on the TFT using the owner's provisioning information, then open
`http://192.168.10.1/`. SoftAP remains active while STA connects, fails, or recovers.
The dashboard assets are embedded, so it needs no cloud service or internet.

## Trying a new Wi-Fi network safely

Last known good (LKG) means the saved network configuration available for reuse.
A new dashboard Connect request starts a temporary candidate. Acceptance means
the attempt started, not that the password worked or was saved.

The candidate must remain connected with a usable IP for the configured 3 s
confirmation period. The manager then checks a single persistent storage write
before making it LKG. Loss of connectivity resets confirmation. Authentication
failure, a 20 s candidate timeout while disconnected, or a save failure abandons
the candidate and restores the previous LKG if available. A system with no LKG
keeps SoftAP for another attempt. These are policy constants, not measured
connection times or guarantees of internet access.

Ordinary STA loss triggers paced attempts using the saved configuration, with a
15 s retry setting. The TFT shows an unavailable STA IP when disconnected;
reconnection restores current information. Disconnect retains LKG and suppresses
retries until another Connect or reboot. Forget also attempts to erase saved
credentials; a storage failure is reported rather than claimed as successful.

## Radio health and peer freshness

Local `READY` means the nRF24 chip was detected, its checked configuration matches,
and the manager started its listener. It does not prove that a peer is online.
`ERROR` reports a local initialization or health problem.

A complete, recognized version-1 PIKU heartbeat or status packet updates peer
freshness. The peer is `UNSEEN` before such a packet, `ONLINE` while the radio is
initialized and the latest peer packet is at most 5 s old, and `STALE` afterward.
Heartbeat age is recorded separately; a status packet also refreshes the peer.

Each radio update processes at most four receive entries. Failed initialization
returns normally and is retried once per configured 5 s interval. Runtime health
is checked at a configured 1 s interval; detected loss enters the same paced
recovery. Sensing, safety, HTTP, and TFT continue to get loop turns. This contains
software radio errors; it does not guarantee operation through electrical damage
to the shared bus or supply.

The standalone loop listens and exposes diagnostics. It does not periodically
send application heartbeats or issue robot driving commands. Radio automatic
acknowledgement can acknowledge reception; that is distinct from a Node V1
application heartbeat. The owner reports both dashboards saw the peer and reboot
reacquisition worked after replacing two defective PIKU jumper wires.

Read [Communication Architecture](docs/COMMUNICATION_ARCHITECTURE.md) for the
link contract, [API](docs/API.md) for exact fields, and
[Testing and Validation](docs/TESTING_AND_VALIDATION.md) for evidence boundaries.
Stage 5B coordinator integration and the combined CPS dashboard are future work.
