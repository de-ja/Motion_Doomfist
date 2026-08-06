#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include <cmath>
#include <cstring>
#include <limits>

#include "DoomfistRadioConfig.h"
#include "MotionPacketV1.h"
#include "Stm32UartBridge.h"

namespace {

constexpr size_t kReceiveQueueLength = 32;
constexpr size_t kTrackedNodeCount = 3;
constexpr uint32_t kStatsPrintIntervalMs = 2000;
constexpr uint32_t kNodeStaleThresholdUs = 1000000;

constexpr Stm32UartConfig kStm32UartConfig = {
    4,       // ESP32 GPIO4 RX <- STM32 D8 / PD8 TX
    5,       // ESP32 GPIO5 TX -> STM32 D9 / PD9 RX
    921600,  // Final target baud rate
};

/// @brief Queue-owned copy of one ESP-NOW receive callback payload.
struct ReceivedMotionFrame {
  uint8_t sourceMac[6];
  MotionPacketV1 packet;
  /// Timestamp captured near radio delivery so queue delay remains measurable.
  uint32_t receivedAtUs;
};

/// @brief Cumulative and per-report health counters for one wearable node.
struct NodeStats {
  bool inUse = false;
  bool hasSequence = false;
  uint8_t nodeId = 0;
  uint8_t sourceMac[6] = {};
  uint32_t receivedTotal = 0;
  uint32_t receivedThisInterval = 0;
  uint32_t missingTotal = 0;
  uint32_t duplicateTotal = 0;
  uint32_t outOfOrderTotal = 0;
  uint32_t lastSequence = 0;

  bool hasArrivalTimestamp = false;
  uint32_t lastArrivalUs = 0;
  uint32_t intervalSampleCount = 0;
  uint64_t intervalSumUs = 0;
  uint64_t intervalSquareSumUs = 0;
  uint32_t intervalMinUs = std::numeric_limits<uint32_t>::max();
  uint32_t intervalMaxUs = 0;

  uint32_t queueDelaySampleCount = 0;
  uint64_t queueDelaySumUs = 0;
  uint32_t queueDelayMaxUs = 0;
};

QueueHandle_t receiveQueue = nullptr;
volatile uint32_t callbackQueueDrops = 0;
volatile uint32_t callbackInvalidLengths = 0;
uint32_t invalidProtocolPackets = 0;
NodeStats nodeStats[kTrackedNodeCount];
Stm32UartBridge stm32Bridge(kStm32UartConfig);
uint32_t lastStatsPrintMs = 0;

/// @brief Copies a valid-length radio payload into the main-loop queue.
///
/// @param sourceMac Station MAC of the transmitting wearable node.
/// @param data ESP-NOW-owned payload buffer, valid only during this callback.
/// @param dataLength Number of bytes available in `data`.
void onEspNowReceive(const uint8_t* sourceMac, const uint8_t* data,
                     int dataLength) {
  if (dataLength != static_cast<int>(sizeof(MotionPacketV1))) {
    ++callbackInvalidLengths;
    return;
  }

  ReceivedMotionFrame frame = {};
  frame.receivedAtUs = micros();
  // Copy both buffers because ESP-NOW owns their storage and may reuse it as
  // soon as this callback returns.
  std::memcpy(frame.sourceMac, sourceMac, sizeof(frame.sourceMac));
  std::memcpy(&frame.packet, data, sizeof(frame.packet));
  // Never block Espressif's Wi-Fi task. A full queue is counted as a drop so
  // overload remains visible in the periodic receiver status.
  if (xQueueSend(receiveQueue, &frame, 0) != pdTRUE) {
    ++callbackQueueDrops;
  }
}

/// @brief Reports a fatal initialization error and leaves the radio inactive.
///
/// @param message Human-readable operation that failed.
/// @param error Espressif error code returned by that operation.
[[noreturn]] void stopWithError(const char* message, esp_err_t error) {
  Serial.printf("# ERROR: %s (esp_err=%d)\n", message,
                static_cast<int>(error));
  while (true) {
    delay(1000);
  }
}

/// @brief Formats a six-byte MAC address for serial diagnostics.
///
/// @param mac Six-byte binary MAC address.
/// @param[out] output Destination for the null-terminated text.
/// @param outputSize Capacity of `output`, including its terminator.
void formatMac(const uint8_t* mac, char* output, size_t outputSize) {
  snprintf(output, outputSize, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0],
           mac[1], mac[2], mac[3], mac[4], mac[5]);
}

/// @brief Finds an existing node record or claims an unused statistics slot.
///
/// @param nodeId Protocol-level node identity.
/// @param sourceMac Current radio MAC associated with the node.
/// @return Node statistics storage, or `nullptr` when all slots are occupied.
NodeStats* findOrCreateNode(uint8_t nodeId, const uint8_t* sourceMac) {
  for (NodeStats& stats : nodeStats) {
    if (stats.inUse && stats.nodeId == nodeId) {
      std::memcpy(stats.sourceMac, sourceMac, sizeof(stats.sourceMac));
      return &stats;
    }
  }
  for (NodeStats& stats : nodeStats) {
    if (!stats.inUse) {
      stats.inUse = true;
      stats.nodeId = nodeId;
      std::memcpy(stats.sourceMac, sourceMac, sizeof(stats.sourceMac));
      return &stats;
    }
  }
  return nullptr;
}

/// @brief Updates loss, duplicate, and ordering counters for one packet.
///
/// @param[in,out] stats Node record to update.
/// @param sequence Sender sequence number from the received packet.
void updateSequenceStats(NodeStats& stats, uint32_t sequence) {
  ++stats.receivedTotal;
  ++stats.receivedThisInterval;

  if (!stats.hasSequence) {
    stats.hasSequence = true;
    stats.lastSequence = sequence;
    return;
  }

  // Modular subtraction handles uint32_t sequence rollover. A distance in the
  // upper half of the range is treated as an older, out-of-order packet.
  const uint32_t forwardDistance = sequence - stats.lastSequence;
  if (forwardDistance == 0) {
    ++stats.duplicateTotal;
  } else if (forwardDistance < 0x80000000UL) {
    if (forwardDistance > 1) {
      stats.missingTotal += forwardDistance - 1;
    }
    stats.lastSequence = sequence;
  } else {
    ++stats.outOfOrderTotal;
  }
}

/// @brief Accumulates packet-spacing jitter and callback-to-loop queue delay.
///
/// @param[in,out] stats Node record to update.
/// @param arrivalUs Timestamp captured in the ESP-NOW callback.
/// @param processingUs Timestamp captured when the main loop handles the frame.
void updateTimingStats(NodeStats& stats, uint32_t arrivalUs,
                       uint32_t processingUs) {
  if (stats.hasArrivalTimestamp) {
    // Unsigned subtraction remains correct when micros() wraps, provided two
    // consecutive packets are less than one timer period apart.
    const uint32_t intervalUs = arrivalUs - stats.lastArrivalUs;
    ++stats.intervalSampleCount;
    stats.intervalSumUs += intervalUs;
    stats.intervalSquareSumUs +=
        static_cast<uint64_t>(intervalUs) * intervalUs;
    if (intervalUs < stats.intervalMinUs) {
      stats.intervalMinUs = intervalUs;
    }
    if (intervalUs > stats.intervalMaxUs) {
      stats.intervalMaxUs = intervalUs;
    }
  }
  stats.hasArrivalTimestamp = true;
  stats.lastArrivalUs = arrivalUs;

  const uint32_t queueDelayUs = processingUs - arrivalUs;
  ++stats.queueDelaySampleCount;
  stats.queueDelaySumUs += queueDelayUs;
  if (queueDelayUs > stats.queueDelayMaxUs) {
    stats.queueDelayMaxUs = queueDelayUs;
  }
}

/// @brief Clears timing aggregates after emitting one reporting window.
///
/// @param[in,out] stats Node record whose cumulative identity/loss state stays
/// intact while interval-only timing fields are reset.
void resetTimingWindow(NodeStats& stats) {
  stats.intervalSampleCount = 0;
  stats.intervalSumUs = 0;
  stats.intervalSquareSumUs = 0;
  stats.intervalMinUs = std::numeric_limits<uint32_t>::max();
  stats.intervalMaxUs = 0;
  stats.queueDelaySampleCount = 0;
  stats.queueDelaySumUs = 0;
  stats.queueDelayMaxUs = 0;
}

/// @brief Validates, accounts for, and offers one queued packet to the bridge.
///
/// @param frame Queue-owned radio frame copied by the receive callback.
void processFrame(const ReceivedMotionFrame& frame) {
  if (!isValidMotionPacket(frame.packet)) {
    ++invalidProtocolPackets;
    return;
  }

  NodeStats* stats = findOrCreateNode(frame.packet.nodeId, frame.sourceMac);
  if (stats == nullptr) {
    ++invalidProtocolPackets;
    return;
  }
  updateSequenceStats(*stats, frame.packet.sequence);
  updateTimingStats(*stats, frame.receivedAtUs, micros());
  // The bridge currently counts offers only; this call becomes the sole UART
  // handoff point once framed transport is enabled.
  stm32Bridge.forward(frame.packet);
}

/// @brief Prints receiver-wide and per-node health for one time window.
///
/// @param reportElapsedMs Actual window duration used to normalize packet rate.
void printStats(uint32_t reportElapsedMs) {
  Serial.printf(
      "# RECEIVER queue_drops=%lu invalid_lengths=%lu invalid_protocol=%lu "
      "uart_offered=%lu\n",
      static_cast<unsigned long>(callbackQueueDrops),
      static_cast<unsigned long>(callbackInvalidLengths),
      static_cast<unsigned long>(invalidProtocolPackets),
      static_cast<unsigned long>(stm32Bridge.packetsOffered()));

  const uint32_t nowUs = micros();
  for (NodeStats& stats : nodeStats) {
    if (!stats.inUse) {
      continue;
    }

    char macText[18];
    formatMac(stats.sourceMac, macText, sizeof(macText));

    const float packetsPerSecond =
        reportElapsedMs > 0
            ? stats.receivedThisInterval * 1000.0f / reportElapsedMs
            : 0.0f;
    const uint32_t ageUs = nowUs - stats.lastArrivalUs;
    const char* status =
        ageUs <= kNodeStaleThresholdUs ? "ONLINE" : "STALE";

    double intervalAverageUs = 0.0;
    double jitterStdDevUs = 0.0;
    uint32_t intervalMinUs = 0;
    if (stats.intervalSampleCount > 0) {
      intervalAverageUs =
          static_cast<double>(stats.intervalSumUs) / stats.intervalSampleCount;
      const double meanSquare =
          static_cast<double>(stats.intervalSquareSumUs) /
          stats.intervalSampleCount;
      const double variance =
          meanSquare - intervalAverageUs * intervalAverageUs;
      // Rounding can produce a tiny negative variance; clamp before sqrt().
      jitterStdDevUs = std::sqrt(variance > 0.0 ? variance : 0.0);
      intervalMinUs = stats.intervalMinUs;
    }

    const double queueDelayAverageUs =
        stats.queueDelaySampleCount > 0
            ? static_cast<double>(stats.queueDelaySumUs) /
                  stats.queueDelaySampleCount
            : 0.0;

    Serial.printf(
        "# NODE id=%u status=%s source=%s rate_hz=%.1f age_ms=%lu "
        "interval_us=%.0f/%lu/%lu jitter_us=%.1f queue_us=%.1f/%lu "
        "total=%lu missing=%lu duplicates=%lu out_of_order=%lu "
        "last_seq=%lu\n",
        stats.nodeId, status, macText, packetsPerSecond,
        static_cast<unsigned long>(ageUs / 1000), intervalAverageUs,
        static_cast<unsigned long>(intervalMinUs),
        static_cast<unsigned long>(stats.intervalMaxUs), jitterStdDevUs,
        queueDelayAverageUs,
        static_cast<unsigned long>(stats.queueDelayMaxUs),
        static_cast<unsigned long>(stats.receivedTotal),
        static_cast<unsigned long>(stats.missingTotal),
        static_cast<unsigned long>(stats.duplicateTotal),
        static_cast<unsigned long>(stats.outOfOrderTotal),
        static_cast<unsigned long>(stats.lastSequence));
    stats.receivedThisInterval = 0;
    resetTimingWindow(stats);
  }
}

}  // namespace

/// @brief Initializes serial diagnostics, ESP-NOW reception, and bridge state.
void setup() {
  Serial.begin(460800);
  delay(1200);

  Serial.println();
  Serial.println("# Doomfist ESP-NOW desk receiver");
  receiveQueue = xQueueCreate(kReceiveQueueLength, sizeof(ReceivedMotionFrame));
  if (receiveQueue == nullptr) {
    stopWithError("could not allocate receive queue", ESP_ERR_NO_MEM);
  }

  if (!WiFi.mode(WIFI_STA)) {
    stopWithError("could not start Wi-Fi station mode", ESP_FAIL);
  }
  // ESP-NOW needs the station interface but not an infrastructure Wi-Fi
  // association, so explicitly leave any remembered access point.
  WiFi.disconnect();
  const esp_err_t channelResult =
      esp_wifi_set_channel(kDoomfistEspNowChannel, WIFI_SECOND_CHAN_NONE);
  if (channelResult != ESP_OK) {
    stopWithError("could not set ESP-NOW channel", channelResult);
  }

  const esp_err_t initResult = esp_now_init();
  if (initResult != ESP_OK) {
    stopWithError("esp_now_init failed", initResult);
  }
  // Espressif invokes this callback in its Wi-Fi task; the callback therefore
  // copies and queues data instead of parsing or printing it directly.
  const esp_err_t callbackResult = esp_now_register_recv_cb(onEspNowReceive);
  if (callbackResult != ESP_OK) {
    stopWithError("could not register receive callback", callbackResult);
  }

  stm32Bridge.begin();
  const String stationMac = WiFi.macAddress();
  Serial.printf("# station_mac=%s channel=%u packet_size=%u bytes\n",
                stationMac.c_str(), kDoomfistEspNowChannel,
                static_cast<unsigned int>(sizeof(MotionPacketV1)));
  Serial.printf("# STM32 UART: %s; RX=GPIO%d TX=GPIO%d baud=%lu\n",
                stm32Bridge.status(), kStm32UartConfig.rxPin,
                kStm32UartConfig.txPin,
                static_cast<unsigned long>(kStm32UartConfig.baud));
  Serial.println("# Waiting for motion nodes; status prints every 2 seconds...");
  lastStatsPrintMs = millis();
}

/// @brief Drains queued frames and emits low-rate link-health summaries.
void loop() {
  ReceivedMotionFrame frame;
  while (xQueueReceive(receiveQueue, &frame, 0) == pdTRUE) {
    processFrame(frame);
  }

  const uint32_t nowMs = millis();
  if (nowMs - lastStatsPrintMs >= kStatsPrintIntervalMs) {
    const uint32_t reportElapsedMs = nowMs - lastStatsPrintMs;
    lastStatsPrintMs = nowMs;
    printStats(reportElapsedMs);
  }
  delay(1);
}
