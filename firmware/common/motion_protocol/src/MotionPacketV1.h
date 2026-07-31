#pragma once

#include <cstddef>
#include <cstdint>

constexpr uint16_t kMotionPacketMagic = 0xD00F;
constexpr uint8_t kMotionPacketVersion = 1;
constexpr uint16_t kMotionFlagGyroCalibratedAndFiltered = 1U << 0;

enum class MotionNodeId : uint8_t {
  LeftArm = 1,
  RightArm = 2,
  Torso = 3,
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

inline bool isValidMotionPacket(const MotionPacketV1& packet) {
  return packet.magic == kMotionPacketMagic &&
         packet.version == kMotionPacketVersion;
}
