#pragma once

#include <Arduino.h>

#include "MotionPacketV1.h"

struct Stm32UartConfig {
  int rxPin;
  int txPin;
  uint32_t baud;
};

class Stm32UartBridge {
 public:
  explicit Stm32UartBridge(Stm32UartConfig config);

  void begin();
  bool forward(const MotionPacketV1& packet);
  const char* status() const;
  uint32_t packetsOffered() const;

 private:
  Stm32UartConfig config_;
  uint32_t packetsOffered_ = 0;
};
