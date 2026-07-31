#include "Stm32UartBridge.h"

Stm32UartBridge::Stm32UartBridge(Stm32UartConfig config) : config_(config) {}

void Stm32UartBridge::begin() {
  // Deliberately do not start Serial1 yet. The UART link needs framing, length,
  // packet type, and CRC before binary data should be sent to the STM32.
}

bool Stm32UartBridge::forward(const MotionPacketV1& packet) {
  (void)packet;
  ++packetsOffered_;
  return false;
}

const char* Stm32UartBridge::status() const {
  return "placeholder only; framed UART output is disabled";
}

uint32_t Stm32UartBridge::packetsOffered() const {
  return packetsOffered_;
}
