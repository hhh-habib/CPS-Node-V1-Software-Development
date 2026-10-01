#include "RadioManager.h"

#include <SPI.h>
#include "NodeConfig.h"
#include "PinConfig.h"

RadioManager::RadioManager()
    : radio_(PinConfig::NRF_CE, PinConfig::NRF_CSN, NodeConfig::NRF_SPI_SPEED_HZ) {
  snapshot_.channel = NodeConfig::NRF_CHANNEL;
}

bool RadioManager::begin() {
  snapshot_.initialized = false;
  snapshot_.chipDetected = false;
  snapshot_.listening = false;

  // DisplayManager owns SPI.begin(); this radio joins that initialized bus.
  if (!radio_.begin(&SPI)) {
    Serial.println("[Radio] ERROR: nRF24 not detected; node services will continue");
    Serial.printf("[Radio] Diagnostic: CE=%d CSN=%d SPI=%luHz\n",
                  PinConfig::NRF_CE, PinConfig::NRF_CSN,
                  static_cast<unsigned long>(NodeConfig::NRF_SPI_SPEED_HZ));
    radio_.printPrettyDetails();
    return false;
  }

  snapshot_.chipDetected = radio_.isChipConnected();
  if (!snapshot_.chipDetected) {
    Serial.println("[Radio] ERROR: RF24 begin returned but chip check failed; node services will continue");
    return false;
  }

  radio_.setAddressWidth(5);
  radio_.setChannel(NodeConfig::NRF_CHANNEL);
  radio_.setDataRate(RF24_250KBPS);
  radio_.setPALevel(RF24_PA_LOW);
  radio_.setAutoAck(true);
  radio_.setCRCLength(RF24_CRC_16);
  radio_.setRetries(NodeConfig::NRF_RETRY_DELAY, NodeConfig::NRF_RETRY_COUNT);
  radio_.enableDynamicPayloads();
  radio_.openWritingPipe(NodeConfig::NRF_PIKU_ADDRESS);
  radio_.openReadingPipe(1, NodeConfig::NRF_NODE_ADDRESS);
  radio_.startListening();

  snapshot_.initialized = true;
  snapshot_.listening = true;
  Serial.printf("[Radio] READY: channel=%u rate=%s PA=%s listening=YES\n",
                snapshot_.channel, dataRateName(), paLevelName());
  return true;
}

void RadioManager::update() {
  if (!snapshot_.initialized) return;

  uint8_t pipe = 0;
  uint8_t packetsProcessed = 0;
  while (packetsProcessed < 4 && radio_.available(&pipe)) {
    const uint8_t length = radio_.getDynamicPayloadSize();
    if (length == 0 || length > 32) {
      radio_.flush_rx();
      Serial.printf("[Radio] Dropped invalid payload length: %u\n", length);
      continue;
    }

    uint8_t payload[32] = {};
    radio_.read(payload, length);
    ++packetsProcessed;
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
  if (length < 3 || payload[0] != NodeConfig::NRF_PROTOCOL_VERSION) return;
  snapshot_.lastPacketType = payload[1];
  snapshot_.lastSourceNode = payload[2];
  if (payload[2] == static_cast<uint8_t>(RadioNode::Piku21RevA)) {
    snapshot_.peerEverSeen = true;
    snapshot_.lastPeerSeenMs = snapshot_.lastRxMs;
  }
}
