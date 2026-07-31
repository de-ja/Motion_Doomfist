#pragma once

#include <cstdint>

// Initial bench-test channel. Every ESP-NOW sender and receiver must use the
// same channel. Revisit this choice after surveying the deployment location.
constexpr uint8_t kDoomfistEspNowChannel = 6;

constexpr uint8_t kEspNowBroadcastMac[6] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};
