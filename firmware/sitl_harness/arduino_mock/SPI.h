#pragma once

#include "SPI_Device.h"
#include "api/HardwareSPI.h"
using namespace arduino;

class SPIClass : public HardwareSPI {
public:
  SPIClass(pin_size_t mosi, pin_size_t miso, pin_size_t sclk);

  uint8_t transfer(uint8_t data);
  uint16_t transfer16(uint16_t data);
  void transfer(void *buf, size_t count);

  // Transaction Functions
  void usingInterrupt(int interruptNumber);
  void notUsingInterrupt(int interruptNumber);
  void beginTransaction(SPISettings settings);
  void endTransaction(void);

  // SPI Configuration methods
  void attachInterrupt();
  void detachInterrupt();

  void begin();
  void end();

protected:
  pin_size_t mosi;
  pin_size_t miso;
  pin_size_t sclk;
  SPI_Bus *bus = nullptr;
};