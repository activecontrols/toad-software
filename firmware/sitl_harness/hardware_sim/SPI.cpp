#include "SPI.h"

SPIClass::SPIClass(pin_size_t mosi, pin_size_t miso, pin_size_t sclk) {
  // TODO SITL - grab SPI bus based on pins
}

uint8_t SPIClass::transfer(uint8_t data) {
  return 0; // TODO SITL - implement
}

uint16_t SPIClass::transfer16(uint16_t data) {
  uint16_t resp_upper = transfer((data & 0xFF00) >> 8);
  uint16_t resp = transfer(data & 0xFF);
  return resp | (resp_upper << 8);
}

void SPIClass::transfer(void *buf, size_t count) {
  for (size_t i = 0; i < count; i++) {
    transfer(((uint8_t *)buf)[i]);
  }
}

// no-ops
void SPIClass::usingInterrupt(int interruptNumber) {}
void SPIClass::notUsingInterrupt(int interruptNumber) {}
void SPIClass::beginTransaction(SPISettings settings) {}
void SPIClass::endTransaction(void) {}
void SPIClass::attachInterrupt() {}
void SPIClass::detachInterrupt() {}
void SPIClass::begin() {}
void SPIClass::end() {}
