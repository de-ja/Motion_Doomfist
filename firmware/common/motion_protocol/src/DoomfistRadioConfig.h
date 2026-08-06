#pragma once

#include <cstdint>

/// @brief Shared ESP-NOW channel used by every wearable and receiver node.
///
/// Channel 6 is an initial bench-test choice. Revisit it after surveying the
/// deployment location for 2.4 GHz interference.
constexpr uint8_t kDoomfistEspNowChannel = 6;

/// @brief IEEE 802.11 broadcast address used during multi-node bring-up.
constexpr uint8_t kEspNowBroadcastMac[6] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};
