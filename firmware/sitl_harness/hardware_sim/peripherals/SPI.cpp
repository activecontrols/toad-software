#include "SPI.h"
#include "sitl_hardware.h"

SPIClass::SPIClass(pin_size_t _mosi, pin_size_t _miso, pin_size_t _sclk) : mosi(_mosi), miso(_miso), sclk(_sclk) {}

uint8_t SPIClass::transfer(uint8_t data) {
  return bus->transfer(data);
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

void SPIClass::begin() {
  for (SPI_Bus *bus_opt : SITL_Hardware::SPIs) {
    if (bus_opt->miso == miso && bus_opt->mosi == mosi && bus_opt->sclk == sclk) {
      bus = bus_opt;
      return;
    }
  }

  ::printf("Failed to find SPI bus with miso=%d, mosi=%d, sclk=%d.\n", miso, mosi, sclk);
  abort();
}

// no-op
void SPIClass::end() {}
