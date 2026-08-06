#include "EspNowTransmitter.h"

#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include <cmath>
#include <cstring>
#include <limits>

namespace {

/// @brief Checks whether a configured peer address was left uninitialized.
bool isZeroMac(const uint8_t* mac) {
  for (size_t index = 0; index < 6; ++index) {
    if (mac[index] != 0) {
      return false;
    }
  }
  return true;
}

/// @brief Scales, rounds, and saturates a float for a signed wire field.
///
/// @param value Physical-unit input value.
/// @param scale Wire-format units per physical unit.
/// @return Saturated signed 16-bit representation.
int16_t scaleToInt16(float value, float scale) {
  const long scaled = std::lround(value * scale);
  if (scaled > std::numeric_limits<int16_t>::max()) {
    return std::numeric_limits<int16_t>::max();
  }
  if (scaled < std::numeric_limits<int16_t>::min()) {
    return std::numeric_limits<int16_t>::min();
  }
  return static_cast<int16_t>(scaled);
}

}  // namespace

bool EspNowTransmitter::begin(const EspNowConfig& config) {
  config_ = config;
  ready_ = false;

  if (!config_.enabled) {
    status_ = "disabled until receiver MAC is configured";
    return false;
  }
  if (isZeroMac(config_.peerMac)) {
    status_ = "receiver MAC is all zeroes";
    return false;
  }
  if (!WiFi.mode(WIFI_STA)) {
    status_ = "failed to start Wi-Fi station mode";
    return false;
  }
  // ESP-NOW uses the station interface directly; an access-point association
  // is unnecessary and could move the radio away from the configured channel.
  WiFi.disconnect();

  if (config_.channel != 0 &&
      esp_wifi_set_channel(config_.channel, WIFI_SECOND_CHAN_NONE) != ESP_OK) {
    status_ = "failed to select ESP-NOW channel";
    return false;
  }
  if (esp_now_init() != ESP_OK) {
    status_ = "esp_now_init failed";
    return false;
  }

  esp_now_peer_info_t peer = {};
  // Copy configuration into Espressif-owned peer storage so the caller's
  // EspNowConfig does not need to outlive begin().
  std::memcpy(peer.peer_addr, config_.peerMac, sizeof(peer.peer_addr));
  peer.channel = config_.channel;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) {
    status_ = "failed to add receiver peer";
    return false;
  }

  ready_ = true;
  status_ = "ready";
  return true;
}

bool EspNowTransmitter::send(const ImuSample& sample) {
  if (!ready_) {
    return false;
  }
  ++sendAttempts_;
  const MotionPacketV1 packet =
      makePacket(sample, config_.nodeId, nextSequence_++);
  // esp_now_send() copies/submits this stack packet before returning. ESP_OK
  // means local acceptance, not application-level delivery at the receiver.
  const bool accepted =
      esp_now_send(config_.peerMac,
                   reinterpret_cast<const uint8_t*>(&packet),
                   sizeof(packet)) == ESP_OK;
  if (accepted) {
    ++sendAccepted_;
  } else {
    ++sendRejected_;
  }
  return accepted;
}

bool EspNowTransmitter::ready() const {
  return ready_;
}

const char* EspNowTransmitter::status() const {
  return status_;
}

uint32_t EspNowTransmitter::sendAttempts() const {
  return sendAttempts_;
}

uint32_t EspNowTransmitter::sendAccepted() const {
  return sendAccepted_;
}

uint32_t EspNowTransmitter::sendRejected() const {
  return sendRejected_;
}

MotionPacketV1 EspNowTransmitter::makePacket(const ImuSample& sample,
                                             uint8_t nodeId,
                                             uint32_t sequence) {
  MotionPacketV1 packet = {};
  packet.magic = kMotionPacketMagic;
  packet.version = kMotionPacketVersion;
  packet.nodeId = nodeId;
  packet.sequence = sequence;
  packet.timestampUs = sample.timestampUs;
  packet.accelMilliG[0] = scaleToInt16(sample.accelXG, 1000.0f);
  packet.accelMilliG[1] = scaleToInt16(sample.accelYG, 1000.0f);
  packet.accelMilliG[2] = scaleToInt16(sample.accelZG, 1000.0f);
  packet.gyroCentiDps[0] = scaleToInt16(sample.gyroXDps, 100.0f);
  packet.gyroCentiDps[1] = scaleToInt16(sample.gyroYDps, 100.0f);
  packet.gyroCentiDps[2] = scaleToInt16(sample.gyroZDps, 100.0f);
  packet.temperatureCentiC = scaleToInt16(sample.temperatureC, 100.0f);
  packet.flags = kMotionFlagGyroCalibratedAndFiltered;
  return packet;
}
