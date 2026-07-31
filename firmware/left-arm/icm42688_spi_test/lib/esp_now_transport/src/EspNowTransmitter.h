#pragma once

#include <Arduino.h>

#include "Icm42688.h"

struct EspNowConfig {
  bool enabled;
  uint8_t peerMac[6];
  uint8_t channel;
  uint8_t nodeId;
};

#pragma pack(push, 1)
struct MotionPacketV1 {
  uint16_t magic;
  uint8_t version;
  uint8_t nodeId;
  uint32_t sequence;
  uint32_t timestampUs;
  int16_t accelMilliG[3];
  int16_t gyroCentiDps[3];
  int16_t temperatureCentiC;
  uint16_t flags;
};
#pragma pack(pop)

static_assert(sizeof(MotionPacketV1) == 28,
              "MotionPacketV1 wire layout changed unexpectedly");

class EspNowTransmitter {
 public:
  bool begin(const EspNowConfig& config);
  bool send(const ImuSample& sample);
  bool ready() const;
  const char* status() const;

 private:
  static MotionPacketV1 makePacket(const ImuSample& sample, uint8_t nodeId,
                                   uint32_t sequence);

  EspNowConfig config_ = {false, {0, 0, 0, 0, 0, 0}, 0, 0};
  uint32_t nextSequence_ = 0;
  bool ready_ = false;
  const char* status_ = "not initialized";
};
