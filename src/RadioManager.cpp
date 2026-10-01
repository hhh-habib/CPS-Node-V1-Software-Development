#include "RadioManager.h"

#include <SPI.h>
#include <string.h>
#include "NodeConfig.h"
#include "PinConfig.h"

RadioManager::RadioManager()
    : radio_(PinConfig::NRF_CE, PinConfig::NRF_CSN, NodeConfig::NRF_SPI_SPEED_HZ) {
  snapshot_.channel = NodeConfig::NRF_CHANNEL;
}

bool RadioManager::begin() {
  return initializeRadio();
}

bool RadioManager::initializeRadio() {
  ++snapshot_.initAttempts;
  snapshot_.lastInitAttemptMs = millis();
  snapshot_.initialized = false;
  snapshot_.chipDetected = false;
  snapshot_.listening = false;
  // Cooperative loop only: display transactions have finished before we enter.
  digitalWrite(PinConfig::TFT_CS, HIGH);
  digitalWrite(PinConfig::NRF_CSN, HIGH);
  digitalWrite(PinConfig::NRF_CE, LOW);

  // DisplayManager owns SPI.begin(); this radio joins that initialized bus.
  // RF24 has bounded internal settling delays; there is no application wait loop.
  if (!radio_.begin(&SPI) || !radio_.isChipConnected()) {
    ++snapshot_.initFailures;
    ++snapshot_.consecutiveInitFailures;
    markUnavailable("CHIP_NOT_DETECTED");
    return false;
  }

  radio_.setAddressWidth(5);
  radio_.setChannel(NodeConfig::NRF_CHANNEL);
  const bool rateSet = radio_.setDataRate(RF24_250KBPS);
  radio_.setPALevel(RF24_PA_LOW);
  radio_.setAutoAck(true);
  radio_.setCRCLength(RF24_CRC_16);
  radio_.setRetries(NodeConfig::NRF_RETRY_DELAY, NodeConfig::NRF_RETRY_COUNT);
  radio_.enableDynamicPayloads();
  radio_.openWritingPipe(NodeConfig::NRF_PIKU_ADDRESS);
  radio_.openReadingPipe(1, NodeConfig::NRF_NODE_ADDRESS);
  if (!rateSet || !radio_.isChipConnected() ||
      radio_.getChannel() != NodeConfig::NRF_CHANNEL ||
      radio_.getDataRate() != RF24_250KBPS || radio_.getCRCLength() != RF24_CRC_16) {
    ++snapshot_.initFailures;
    ++snapshot_.consecutiveInitFailures;
    markUnavailable("CONFIG_CHECK_FAILED");
    return false;
  }
  radio_.startListening();

  if (snapshot_.initAttempts > 1) ++snapshot_.recoveries;
  snapshot_.consecutiveInitFailures = 0;
  snapshot_.chipDetected = true;
  snapshot_.initialized = true;
  snapshot_.listening = true;
  lastError_ = "NONE";
  lastHealthCheckMs_ = millis();
  Serial.printf("[Radio] READY: channel=%u rate=%s PA=%s listening=YES\n",
                snapshot_.channel, dataRateName(), paLevelName());
  return true;
}

void RadioManager::update() {
  const uint32_t nowMs = millis();
  if (!snapshot_.initialized) {
    if (nowMs - snapshot_.lastInitAttemptMs >= NodeConfig::NRF_INIT_RETRY_INTERVAL_MS) {
      initializeRadio();
    }
    return;
  }
  if (nowMs - lastHealthCheckMs_ >= NodeConfig::NRF_HEALTH_INTERVAL_MS) {
    lastHealthCheckMs_ = nowMs;
    if (!radio_.isChipConnected() || radio_.getChannel() != NodeConfig::NRF_CHANNEL ||
        radio_.getDataRate() != RF24_250KBPS || radio_.getCRCLength() != RF24_CRC_16) {
      ++snapshot_.hardwareErrors;
      snapshot_.lastInitAttemptMs = nowMs; // Pace recovery after detected loss too.
      markUnavailable("HARDWARE_LOST");
      return;
    }
  }

  uint8_t pipe = 0;
  uint8_t packetsProcessed = 0;
  while (packetsProcessed < 4 && radio_.available(&pipe)) {
    ++packetsProcessed; // Invalid FIFO entries consume the same bounded budget.
    const uint8_t length = radio_.getDynamicPayloadSize();
    if (length == 0 || length > 32) {
      radio_.flush_rx();
      ++snapshot_.invalidRxPackets;
      break;
    }

    uint8_t payload[32] = {};
    radio_.read(payload, length);
    ++snapshot_.rxPackets;
    snapshot_.lastRxMs = millis();
    recordPacketMetadata(payload, length);
  }
}

bool RadioManager::send(const RadioPacket& packet) {
  if (!snapshot_.initialized) {
    ++snapshot_.txFailure;
    return false;
  }

  radio_.stopListening();
  snapshot_.listening = false;
  const bool sent = radio_.write(&packet, sizeof(packet));
  snapshot_.lastTxMs = millis();
  if (sent) ++snapshot_.txSuccess;
  else ++snapshot_.txFailure;
  radio_.startListening();
  snapshot_.listening = true;
  return sent;
}

const RadioSnapshot& RadioManager::snapshot() const { return snapshot_; }

const char* RadioManager::hardwareStateName() const {
  return snapshot_.initialized && snapshot_.chipDetected ? "READY" : "ERROR";
}

const char* RadioManager::peerStateName() const {
  if (!snapshot_.peerEverSeen) return "UNSEEN";
  if (!snapshot_.initialized) return "STALE";
  return millis() - snapshot_.lastPeerSeenMs <= NodeConfig::NRF_PEER_STALE_MS ? "ONLINE" : "STALE";
}

const char* RadioManager::dataRateName() const { return "250KBPS"; }
const char* RadioManager::paLevelName() const { return "LOW"; }

const char* RadioManager::lastPacketTypeName() const {
  switch (static_cast<RadioPacketType>(snapshot_.lastPacketType)) {
    case RadioPacketType::Heartbeat: return "HEARTBEAT";
    case RadioPacketType::Status: return "STATUS";
    case RadioPacketType::Command: return "COMMAND";
    case RadioPacketType::Acknowledgement: return "ACK";
    default: return "UNKNOWN";
  }
}

const char* RadioManager::lastSourceName() const {
  switch (static_cast<RadioNode>(snapshot_.lastSourceNode)) {
    case RadioNode::NodeV1: return "NODE-V1";
    case RadioNode::Piku21RevA: return "PIKU-2.1-REV-A";
    default: return "UNKNOWN";
  }
}

void RadioManager::recordPacketMetadata(const uint8_t* payload, uint8_t length) {
  if (length != sizeof(RadioPacket) || payload[0] != NodeConfig::NRF_PROTOCOL_VERSION ||
      payload[1] < static_cast<uint8_t>(RadioPacketType::Heartbeat) ||
      payload[1] > static_cast<uint8_t>(RadioPacketType::Acknowledgement)) {
    ++snapshot_.invalidRxPackets;
    return;
  }
  snapshot_.lastPacketType = payload[1];
  snapshot_.lastSourceNode = payload[2];
  if (payload[2] == static_cast<uint8_t>(RadioNode::Piku21RevA) &&
      (payload[1] == static_cast<uint8_t>(RadioPacketType::Heartbeat) ||
       payload[1] == static_cast<uint8_t>(RadioPacketType::Status))) {
    snapshot_.peerEverSeen = true;
    snapshot_.lastPeerSeenMs = snapshot_.lastRxMs;
    if (payload[1] == static_cast<uint8_t>(RadioPacketType::Heartbeat)) {
      snapshot_.heartbeatEverSeen = true;
      snapshot_.lastHeartbeatMs = snapshot_.lastRxMs;
    }
  }
}

const char* RadioManager::lastError() const { return lastError_; }

void RadioManager::markUnavailable(const char* reason) {
  // Report transitions, then only once per minute for persistent boot failures.
  if (strcmp(lastError_, reason) != 0 || snapshot_.consecutiveInitFailures % 12 == 0) {
    Serial.printf("[Radio] ERROR: %s CE=%d CSN=%d attempts=%lu; services continue\n",
                  reason, PinConfig::NRF_CE, PinConfig::NRF_CSN,
                  static_cast<unsigned long>(snapshot_.initAttempts));
  }
  lastError_ = reason;
  snapshot_.initialized = false;
  snapshot_.chipDetected = false;
  snapshot_.listening = false;
  digitalWrite(PinConfig::NRF_CE, LOW);
  digitalWrite(PinConfig::NRF_CSN, HIGH);
}
