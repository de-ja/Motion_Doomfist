#pragma once

#include <cstddef>
#include <cstdint>

/// @brief Marker used to reject unrelated or misaligned radio payloads.
constexpr uint16_t kMotionPacketMagic = 0xD00F;
/// @brief Version of the packed motion packet wire layout.
constexpr uint8_t kMotionPacketVersion = 1;
/// @brief Indicates that gyro bias correction and filtering were applied.
constexpr uint16_t kMotionFlagGyroCalibratedAndFiltered = 1U << 0;

/// @brief Stable identifiers for wearable motion sources.
enum class MotionNodeId : uint8_t {
  LeftArm = 1,   ///< Left forearm sensor node.
  RightArm = 2,  ///< Right forearm sensor node.
  Torso = 3,     ///< Chest-mounted sensor node.
};

#pragma pack(push, 1)
/// @brief Version 1 motion sample transmitted over ESP-NOW.
///
/// All multi-byte fields use the ESP32's little-endian byte order. Packing is
/// part of the wire protocol and is guarded by the size assertion below.
struct MotionPacketV1 {
  uint16_t magic;               ///< Must equal `kMotionPacketMagic`.
  uint8_t version;              ///< Must equal `kMotionPacketVersion`.
  uint8_t nodeId;               ///< One of the `MotionNodeId` values.
  uint32_t sequence;            ///< Increments once per submitted packet.
  uint32_t timestampUs;         ///< Sender sample time from `micros()`.
  int16_t accelMilliG[3];       ///< X/Y/Z acceleration in 0.001 g units.
  int16_t gyroCentiDps[3];      ///< X/Y/Z angular rate in 0.01 deg/s units.
  int16_t temperatureCentiC;    ///< Sensor temperature in 0.01 degrees C.
  uint16_t flags;               ///< Processing-state bit mask.
};
#pragma pack(pop)

static_assert(sizeof(MotionPacketV1) == 28,
              "MotionPacketV1 wire layout changed unexpectedly");

/// @brief Checks the protocol marker and version of a received packet.
///
/// @param packet Packet to validate before its payload is consumed.
/// @return true when the packet belongs to the supported wire protocol.
inline bool isValidMotionPacket(const MotionPacketV1& packet) {
  return packet.magic == kMotionPacketMagic &&
         packet.version == kMotionPacketVersion;
}
