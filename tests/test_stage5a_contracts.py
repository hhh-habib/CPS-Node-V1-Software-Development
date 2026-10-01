"""Stage 5A software source contracts, not physical or runtime reliability tests.

Run: python -B -m unittest discover -s tests -v
Only Python's standard library is required. Deno/Node JS parsing and live sibling
coordinator comparison run when those tools/references are available.
"""

from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
REFERENCE = ROOT.parent / "CPS Node V1 Stage 4 Coordinator Integration"


def source(path):
    return (ROOT / path).read_text(encoding="utf-8")


def body(text, signature):
    """Return a C++ function body; ignore braces inside comments and strings."""
    start = text.index("{", text.index(signature))
    tokens = re.finditer(r'//[^\n]*|/\*[\s\S]*?\*/|"(?:\\.|[^"\\])*"|'
                         r"'(?:\\.|[^'\\])*'|[{}]", text[start:])
    depth = 0
    for token in tokens:
        if token.group() == "{":
            depth += 1
        elif token.group() == "}":
            depth -= 1
            if depth == 0:
                return text[start + 1:start + token.start()]
    raise ValueError("Unclosed C++ function")


def constant(text, name):
    return re.search(r"\b" + name + r"(?:\[[^]]*\])?\s*=\s*([^;]+);", text).group(1).strip()


class Stage5AContracts(unittest.TestCase):
    def test_current_pin_map_and_unique_ownership(self):
        pins = dict((name, int(value)) for name, value in
                    re.findall(r"constexpr int (\w+) = (\d+);", source("include/PinConfig.h")))
        self.assertEqual(pins, {"MQ2": 4, "DHT22": 5, "FLAME_DIGITAL": 6,
                                "TFT_RST": 8, "TFT_DC": 9, "TFT_CS": 10,
                                "SPI_MOSI": 11, "SPI_SCK": 12, "SPI_MISO": 13,
                                "NRF_CE": 14, "NRF_CSN": 15})
        self.assertEqual(len(set(pins.values())), len(pins))

    def test_retired_hardware_absent_from_production(self):
        for folder in ("src", "include"):
            for file in (ROOT / folder).glob("*"):
                self.assertNotRegex(file.read_text(encoding="utf-8"),
                                    r"(?i)RadarManager|ServoScanner|SG90|HC.?SR04|ultrasonic|radarCanvas|radarState")
        self.assertNotRegex(source("platformio.ini"), r"(?i)servo|radar")
        # Preserve the existing capability=false compatibility declaration.
        self.assertNotRegex(source("src/WebDashboardAssets.cpp"), r"(?i)radar")

    def test_shared_spi_bringup_order(self):
        display = body(source("src/DisplayManager.cpp"), "void DisplayManager::begin()")
        for safe_pin in ("digitalWrite(PinConfig::TFT_CS, HIGH)",
                         "digitalWrite(PinConfig::NRF_CSN, HIGH)",
                         "digitalWrite(PinConfig::NRF_CE, LOW)"):
            self.assertLess(display.index(safe_pin), display.index("SPI.begin("))
        self.assertEqual(display.count("SPI.begin("), 1)
        self.assertLess(display.index("SPI.begin("), display.index("tft_.initR("))
        init = body(source("src/RadioManager.cpp"), "bool RadioManager::initializeRadio()")
        self.assertIn("radio_.begin(&SPI)", init)
        self.assertNotRegex(re.sub(r"//[^\n]*", "", init), r"\bSPI\.begin\s*\(")
        self.assertLess(init.index("digitalWrite(PinConfig::TFT_CS, HIGH)"), init.index("radio_.begin(&SPI)"))
        setup = body(source("src/main.cpp"), "void setup()")
        self.assertLess(setup.index("display.begin()"), setup.index("radio.begin()"))

    def test_radio_failure_nonfatal(self):
        init = body(source("src/RadioManager.cpp"), "bool RadioManager::initializeRadio()")
        self.assertIn('markUnavailable("CHIP_NOT_DETECTED")', init)
        self.assertIn('markUnavailable("CONFIG_CHECK_FAILED")', init)
        self.assertIn("return false;", init)
        setup = body(source("src/main.cpp"), "void setup()")
        self.assertRegex(setup, r"radio.begin\(\);\s*network.begin\(\);\s*telemetry.begin\(\);\s*communication.begin\(\);")
        self.assertNotRegex(source("src/RadioManager.cpp"), r"restart\s*\(|while\s*\(\s*(true|1)\s*\)")
        unavailable = body(source("src/RadioManager.cpp"), "void RadioManager::markUnavailable(")
        for field in ("initialized", "chipDetected", "listening"):
            self.assertIn(f"snapshot_.{field} = false", unavailable)

    def test_retry_is_one_paced_attempt_per_pass(self):
        update = body(source("src/RadioManager.cpp"), "void RadioManager::update()")
        self.assertIn("nowMs - snapshot_.lastInitAttemptMs >= NodeConfig::NRF_INIT_RETRY_INTERVAL_MS", update)
        self.assertEqual(update.count("initializeRadio();"), 1)
        self.assertRegex(update, r"initializeRadio\(\);\s*}\s*return;")
        self.assertGreaterEqual(int(constant(source("include/NodeConfig.h"), "NRF_INIT_RETRY_INTERVAL_MS")), 5000)
        init = body(source("src/RadioManager.cpp"), "bool RadioManager::initializeRadio()")
        self.assertNotRegex(init, r"\b(for|while)\s*\(|delay\s*\(|tft_\.")
        self.assertIn("snapshot_.consecutiveInitFailures = 0", init)
        self.assertLess(init.index("radio_.startListening()"), init.index("snapshot_.initialized = true"))

    def test_runtime_radio_health_and_receive_budget(self):
        update = body(source("src/RadioManager.cpp"), "void RadioManager::update()")
        self.assertIn("NRF_HEALTH_INTERVAL_MS", update)
        self.assertIn('markUnavailable("HARDWARE_LOST")', update)
        self.assertIn("snapshot_.lastInitAttemptMs = nowMs", update)
        self.assertIn("while (packetsProcessed < 4", update)
        self.assertLess(update.index("++packetsProcessed"), update.index("getDynamicPayloadSize()"))
        invalid = update[update.index("if (length == 0"):update.index("uint8_t payload")]
        self.assertIn("break;", invalid)
        self.assertNotIn("Serial.", invalid)

    def test_rf_contract_expected_constants(self):
        config = source("include/NodeConfig.h")
        for name, value in {"NRF_CHANNEL": "76", "NRF_PROTOCOL_VERSION": "1",
                            "NRF_NODE_ADDRESS": "{'N', 'V', '1', '0', '1'}",
                            "NRF_PIKU_ADDRESS": "{'P', '2', '1', 'R', 'A'}"}.items():
            self.assertEqual(constant(config, name), value)
        radio = source("src/RadioManager.cpp")
        for setting in ("setAddressWidth(5)", "setDataRate(RF24_250KBPS)", "setAutoAck(true)",
                        "setCRCLength(RF24_CRC_16)", "setPALevel(RF24_PA_LOW)", "enableDynamicPayloads()"):
            self.assertIn(setting, radio)
        types = source("include/RadioTypes.h")
        packet = body(types, "struct __attribute__((packed)) RadioPacket")
        self.assertEqual(re.findall(r"\b(uint\d+_t)\s+\w+\s*=", packet),
                         ["uint8_t"] * 4 + ["uint16_t"] + ["uint8_t"] * 2 + ["uint32_t"])
        self.assertIn("sizeof(RadioPacket) == 12", types)

    def test_rf_contract_matches_readonly_coordinator(self):
        if not REFERENCE.is_dir():
            self.skipTest("Read-only coordinator sibling unavailable; canonical contract still checked")
        ref = (REFERENCE / "include/NodeConfig.h").read_text(encoding="utf-8")
        for name in ("NRF_CHANNEL", "NRF_PROTOCOL_VERSION", "NRF_NODE_ADDRESS", "NRF_PIKU_ADDRESS"):
            self.assertEqual(constant(source("include/NodeConfig.h"), name), constant(ref, name))
        types = (REFERENCE / "include/RadioTypes.h").read_text(encoding="utf-8")
        for enum in ("enum class RadioPacketType", "enum class RadioNode"):
            self.assertEqual(body(source("include/RadioTypes.h"), enum), body(types, enum))
        packet = body(types, "struct __attribute__((packed)) RadioPacket")
        self.assertEqual(re.findall(r"\b(uint\d+_t)\s+\w+\s*=", packet),
                         re.findall(r"\b(uint\d+_t)\s+\w+\s*=", body(source("include/RadioTypes.h"), "struct __attribute__((packed)) RadioPacket")))
        ref_radio = (REFERENCE / "src/RadioManager.cpp").read_text(encoding="utf-8")
        for setting in ("setDataRate(RF24_250KBPS)", "setCRCLength(RF24_CRC_16)", "setAutoAck(true)"):
            self.assertIn(setting, ref_radio)

    def test_peer_and_heartbeat_require_complete_valid_packet(self):
        metadata = body(source("src/RadioManager.cpp"), "void RadioManager::recordPacketMetadata(")
        self.assertLess(metadata.index("length != sizeof(RadioPacket)"), metadata.index("snapshot_.peerEverSeen = true"))
        self.assertIn("payload[0] != NodeConfig::NRF_PROTOCOL_VERSION", metadata)
        self.assertIn("RadioNode::Piku21RevA", metadata)
        self.assertIn("RadioPacketType::Heartbeat", metadata)
        self.assertIn("snapshot_.heartbeatEverSeen = true", metadata)
        peer = body(source("src/RadioManager.cpp"), "const char* RadioManager::peerStateName()")
        self.assertIn('if (!snapshot_.initialized) return "STALE"', peer)
        self.assertIn("NRF_PEER_STALE_MS", peer)

    def test_candidate_submission_does_not_persist(self):
        connect = body(source("src/NetworkManager.cpp"), "bool NetworkManager::connectSta(")
        self.assertIn("candidateActive_ = true", connect)
        self.assertIn("candidateConfirming_ = false", connect)
        self.assertNotIn("preferences_", connect)
        self.assertNotIn("lkgSsid_ =", connect)
        self.assertNotIn("lkgPassword_ =", connect)

    def test_stable_confirmation_gates_promotion(self):
        update = body(source("src/NetworkManager.cpp"), "void NetworkManager::update()")
        connected = body(update, "if (staConnected())")
        candidate = body(connected, "if (candidateActive_)")
        stable = body(candidate, "if (nowMs - candidateConnectedMs_ >= NodeConfig::WIFI_CANDIDATE_CONFIRM_MS)")
        self.assertIn("promoteCandidate();", stable)
        self.assertEqual(update.count("promoteCandidate()"), 1)
        self.assertIn("candidateConfirming_ = false", update[update.index("return;"):])
        config = source("include/NodeConfig.h")
        self.assertEqual(constant(config, "WIFI_CANDIDATE_CONFIRM_MS"), "3000")
        self.assertEqual(constant(config, "WIFI_CANDIDATE_TIMEOUT_MS"), "20000")

    def test_failed_candidate_restores_lkg(self):
        update = body(source("src/NetworkManager.cpp"), "void NetworkManager::update()")
        self.assertIn('failCandidate("AUTH_FAILED")', update)
        self.assertIn("WIFI_CANDIDATE_TIMEOUT_MS", update)
        fail = body(source("src/NetworkManager.cpp"), "void NetworkManager::failCandidate(")
        self.assertIn("restoreLkg()", fail)
        self.assertIn("if (lkgAvailable_) beginAssociation()", fail)
        self.assertNotIn("preferences_", fail)
        restore = body(source("src/NetworkManager.cpp"), "void NetworkManager::restoreLkg()")
        self.assertIn("staSsid_ = lkgSsid_", restore)
        self.assertIn("staPassword_ = lkgPassword_", restore)
        self.assertIn("candidateActive_ = false", restore)

    def test_atomic_persistence_and_write_failure(self):
        promote = body(source("src/NetworkManager.cpp"), "void NetworkManager::promoteCandidate()")
        self.assertEqual(promote.count("preferences_.putString("), 1)
        self.assertIn('putString("lkg", record) == record.length()', promote)
        failed = body(promote, "if (!saved)")
        self.assertIn('failCandidate("LKG_SAVE_FAILED")', failed)
        self.assertIn("return;", failed)
        self.assertLess(promote.index("if (!saved)"), promote.index("lkgSsid_ = staSsid_"))
        load = body(source("src/NetworkManager.cpp"), "void NetworkManager::loadCredentials()")
        self.assertIn('getString("ssid", "")', load)
        self.assertIn('getString("lkg", "")', load)

    def test_disconnect_forget_and_reconnect_policy(self):
        disconnect = body(source("src/NetworkManager.cpp"), "void NetworkManager::disconnectSta(")
        forget = body(disconnect, "if (forgetCredentials)")
        self.assertIn("preferences_.clear()", forget)
        self.assertIn("lkgAvailable_ = false", forget)
        self.assertIn("restoreLkg()", disconnect)
        self.assertIn("reconnectEnabled_ = false", disconnect)
        self.assertIn("WiFi.setAutoReconnect(false)", source("src/NetworkManager.cpp"))
        handler = body(source("src/CommunicationManager.cpp"), "void CommunicationManager::handleWifiDisconnect(")
        self.assertIn('sendApiError(500, "forget_save_failed")', handler)
        self.assertEqual(constant(source("include/NodeConfig.h"), "WIFI_RETRY_INTERVAL_MS"), "15000")

    def test_sta_reachability_requires_current_ip(self):
        connected = body(source("src/NetworkManager.cpp"), "bool NetworkManager::staConnected()")
        self.assertIn("WiFi.status() == WL_CONNECTED", connected)
        self.assertIn("reconnectEnabled_", connected)
        self.assertIn("static_cast<uint32_t>(WiFi.localIP()) != 0", connected)
        self.assertIn("esp_wifi_sta_get_ap_info(&currentAp)", connected)
        self.assertIn("strncmp(", connected)
        ip = body(source("src/NetworkManager.cpp"), "String NetworkManager::staIp()")
        self.assertIn('staConnected() ? WiFi.localIP().toString() : "0.0.0.0"', ip)
        ssid = body(source("src/NetworkManager.cpp"), "String NetworkManager::staSsid()")
        self.assertIn("staConnected() ? WiFi.SSID()", ssid)
        self.assertNotIn("gatewayIP", source("src/NetworkManager.cpp"))

    def test_ap_and_mdns_follow_separate_interfaces(self):
        network = source("src/NetworkManager.cpp")
        self.assertIn("WiFi.mode(WIFI_AP_STA)", network)
        self.assertIn("WiFi.softAPIP().toString()", body(network, "String NetworkManager::apIp()"))
        self.assertNotRegex(network, r"softAPdisconnect|WiFi\.mode\(WIFI_STA\)|WiFi\.disconnect\(true")
        mdns = body(network, "void NetworkManager::updateMdns()")
        self.assertIn("stopMdns()", body(mdns, "if (!staConnected())"))
        self.assertIn("stopMdns()", body(network, "void NetworkManager::failCandidate("))

    def test_tft_live_ip_page_and_alarm_priority(self):
        display = source("src/DisplayManager.cpp")
        update = body(display, "void DisplayManager::update(")
        self.assertLess(update.index("safety.alarmActive()"), update.index("DISPLAY_PAGE_INTERVAL_MS"))
        self.assertIn("networkPage_ = !networkPage_", update)
        page = body(display, "void DisplayManager::updateNetworkPage(")
        self.assertIn('connected ? String("STA IP ") + network.staIp() : "STA IP -- UNAVAILABLE"', page)
        self.assertIn('String("AP IP ") + network.apIp()', page)
        self.assertIn("network.staSsid()", page)
        self.assertIn("NodeConfig::AP_SSID", page)
        self.assertIn("network.apActive()", page)
        field = body(display, "void DisplayManager::updateNetworkField(")
        self.assertIn("if (lastNetwork_[index] == value) return", field)
        self.assertNotIn("fillScreen", field)
        self.assertNotIn("fillScreen", page)
        self.assertIn("value.substring(25, 50)", field) # Full 32-byte SSIDs fit.
        self.assertLessEqual(len("STA IP 255.255.255.255"), 25)
        self.assertLessEqual(119 + 8, 128)

    def test_no_application_waits_or_loop_scans(self):
        for file in ("src/NetworkManager.cpp", "src/RadioManager.cpp", "src/DisplayManager.cpp", "src/main.cpp"):
            self.assertNotRegex(source(file), r"\bdelay(?:Microseconds)?\s*\(|waitForConnectResult\s*\(")
        self.assertNotIn("scanNetworks", body(source("src/NetworkManager.cpp"), "void NetworkManager::update()"))
        self.assertIn("WiFi.scanNetworks(true, true)", source("src/NetworkManager.cpp"))

    def test_communication_brackets_dht_and_safety_remains_central(self):
        loop = body(source("src/main.cpp"), "void loop()")
        dht = loop.index("sensors.updateBackground()")
        self.assertIn("communication.update()", loop[:dht])
        self.assertIn("communication.update()", loop[dht:])
        self.assertIn("radio.update()", loop[:dht])
        self.assertIn("radio.update()", loop[dht:])
        self.assertLess(loop.index("safety.update", dht), loop.index("communication.update", dht))
        config = source("include/NodeConfig.h")
        for name, value in {"FAST_SENSOR_INTERVAL_MS": "100", "DHT_INTERVAL_MS": "2500",
                            "MQ2_WARMUP_MS": "60000", "TELEMETRY_INTERVAL_MS": "250",
                            "DISPLAY_INTERVAL_MS": "400"}.items():
            self.assertEqual(constant(config, name), value)
        self.assertIn("snapshot_.temperatureValid = !isnan(temperature)", source("src/SensorManager.cpp"))

    def test_existing_routes_preserved_and_no_coordinator_route(self):
        routes = set(re.findall(r'server_?\.on\("([^"]+)"',
                                source("src/CommunicationManager.cpp") + source("src/WebDashboard.cpp")))
        self.assertEqual(routes, {"/", "/dashboard.css", "/dashboard.js", "/api/telemetry", "/api/ping",
                                  "/api/wifi/scan", "/api/wifi/connect", "/api/wifi/disconnect", "/api/wifi/forget"})
        self.assertNotIn("/cps", source("src/WebDashboardAssets.cpp"))

    def test_telemetry_compatibility_and_no_password_output(self):
        telemetry = source("src/TelemetryManager.cpp")
        keys = set(re.findall(r'\\"(\w+)\\":', telemetry))
        self.assertTrue({"schema_version", "node_id", "node_name", "node_role", "capabilities", "seq",
                         "uptime_ms", "frame_age_ms", "environment", "validity", "age_ms", "temperature_c",
                         "humidity_pct", "gas_raw", "gas_filtered", "mq2_warming_up", "flame", "nrf24",
                         "hardware", "initialized", "chip_detected", "listening", "channel", "data_rate",
                         "pa_level", "rx_packets", "tx_success", "tx_failure", "last_rx_age_ms", "last_tx_age_ms",
                         "peer", "peer_ever_seen", "last_packet_type", "last_source", "alarm", "thresholds",
                         "wifi", "ap", "sta", "ssid", "ip", "connected", "configured", "status", "clients",
                         "rssi", "quality_pct", "quality", "hostname", "mdns_active", "mdns_url", "system",
                         "free_heap", "free_psram", "firmware", "build", "flash_bytes", "communication",
                         "frames_served", "ping_requests", "wifi_requests", "api_errors"}.issubset(keys))
        self.assertEqual(constant(source("include/NodeConfig.h"), "TELEMETRY_SCHEMA_VERSION"), '"1.1.0"')
        self.assertNotRegex(telemetry, r"(?i)password|passwd")
        for log in re.findall(r"Serial\.(?:printf|println)\([^;]+;", source("src/NetworkManager.cpp")):
            self.assertNotRegex(log, r"(?i)password|record")

    def test_dashboard_javascript_parses(self):
        script = re.search(r'DASHBOARD_JS\[\].*?R"NODEJS\(([\s\S]*?)\)NODEJS";',
                           source("src/WebDashboardAssets.cpp")).group(1)
        runtime = shutil.which("deno") or shutil.which("node")
        if runtime is None:
            self.skipTest("No JavaScript parser available")
        with tempfile.TemporaryDirectory(prefix="nodev1-stage5a-js-") as folder:
            path = Path(folder) / "dashboard.js"
            path.write_text(script, encoding="utf-8")
            args = [runtime, "--check", str(path)] if Path(runtime).stem.lower() == "node" else [
                runtime, "eval", "--no-config", "new Function(Deno.readTextFileSync(Deno.args[0]));", str(path)]
            result = subprocess.run(args, capture_output=True, text=True, encoding="utf-8", timeout=30)
            self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    unittest.main()
