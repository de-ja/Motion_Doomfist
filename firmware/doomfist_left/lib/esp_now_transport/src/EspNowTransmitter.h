#pragma once

#include <Arduino.h>

#include "Icm42688.h"
#include "MotionPacketV1.h"

/// @brief ESP-NOW peer and source-node configuration.
struct EspNowConfig {
  bool enabled;       ///< Allows radio initialization when true.
  uint8_t peerMac[6]; ///< Destination MAC or broadcast address.
  uint8_t channel;    ///< Fixed 2.4 GHz Wi-Fi channel.
  uint8_t nodeId;     ///< Source identifier stored in every packet.
};

/// @brief Packages calibrated IMU samples and submits them through ESP-NOW.
class EspNowTransmitter {
 public:
  /// @brief Initializes Wi-Fi station mode, ESP-NOW, and the configured peer.
  ///
  /// @param config Radio channel, peer address, and source node identity.
  /// @return true when ESP-NOW is ready to accept motion packets.
  bool begin(const EspNowConfig& config);

  /// @brief Converts and submits one IMU sample to the configured peer.
  ///
  /// @param sample Calibrated physical-unit sensor sample.
  /// @return true when the ESP-NOW driver accepts the frame for transmission.
  /// @note Acceptance does not prove that the receiver processed the packet.
  bool send(const ImuSample& sample);

  /// @brief Reports whether initialization completed successfully.
  ///
  /// @return true when `begin()` configured a usable ESP-NOW peer.
  bool ready() const;

  /// @brief Returns the latest initialization status text.
  ///
  /// @return Static status string valid for program lifetime.
  const char* status() const;

  /// @brief Returns total calls that reached `esp_now_send()`.
  ///
  /// @return Cumulative local submission-attempt count.
  uint32_t sendAttempts() const;

  /// @brief Returns submissions accepted by the local ESP-NOW driver.
  ///
  /// @return Cumulative accepted-submission count.
  uint32_t sendAccepted() const;

  /// @brief Returns submissions rejected immediately by the local driver.
  ///
  /// @return Cumulative rejected-submission count.
  uint32_t sendRejected() const;

 private:
  /// @brief Quantizes a physical-unit sample into the shared wire format.
  ///
  /// @param sample Calibrated IMU sample to encode.
  /// @param nodeId Source node identifier written into the packet.
  /// @param sequence Monotonic sender sequence number.
  /// @return Fully initialized version 1 motion packet.
  static MotionPacketV1 makePacket(const ImuSample& sample, uint8_t nodeId,
                                   uint32_t sequence);

  EspNowConfig config_ = {false, {0, 0, 0, 0, 0, 0}, 0, 0};
  uint32_t nextSequence_ = 0;
  uint32_t sendAttempts_ = 0;
  uint32_t sendAccepted_ = 0;
  uint32_t sendRejected_ = 0;
  bool ready_ = false;
  const char* status_ = "not initialized";
};
