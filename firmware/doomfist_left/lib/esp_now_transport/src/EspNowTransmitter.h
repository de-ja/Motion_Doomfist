#pragma once

#include <Arduino.h>

#include "Icm42688.h"
#include "MotionPacketV1.h"

struct EspNowConfig {
  bool enabled;
  uint8_t peerMac[6];
  uint8_t channel;
  uint8_t nodeId;
};

class EspNowTransmitter {
 public:
  bool begin(const EspNowConfig& config);
  bool send(const ImuSample& sample);
  bool ready() const;
  const char* status() const;
  uint32_t sendAttempts() const;
  uint32_t sendAccepted() const;
  uint32_t sendRejected() const;

 private:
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
