#pragma once

#include <Arduino.h>

#include "MotionPacketV1.h"

/// @brief Hardware configuration reserved for the desk receiver UART.
struct Stm32UartConfig {
  int rxPin;      ///< ESP32 receive pin connected to STM32 USART3_TX.
  int txPin;      ///< ESP32 transmit pin connected to STM32 USART3_RX.
  uint32_t baud;  ///< UART bit rate in bits per second.
};

/// @brief Placeholder boundary between ESP-NOW reception and STM32 UART.
///
/// The bridge deliberately does not transmit until a framed, checksummed UART
/// protocol is implemented. It currently records offered packet counts only.
class Stm32UartBridge {
 public:
  /// @brief Stores the UART pins and baud rate for later initialization.
  ///
  /// @param config Receiver-to-STM32 UART configuration.
  explicit Stm32UartBridge(Stm32UartConfig config);

  /// @brief Initializes the bridge when framed UART output becomes available.
  void begin();

  /// @brief Offers a validated motion packet to the UART boundary.
  ///
  /// @param packet Validated ESP-NOW motion packet.
  /// @return false while binary UART transmission remains disabled.
  bool forward(const MotionPacketV1& packet);

  /// @brief Returns a human-readable description of bridge readiness.
  ///
  /// @return Static status string that remains valid for program lifetime.
  const char* status() const;

  /// @brief Returns the number of validated packets offered to the bridge.
  ///
  /// @return Cumulative packet count since startup.
  uint32_t packetsOffered() const;

 private:
  Stm32UartConfig config_;
  uint32_t packetsOffered_ = 0;
};
