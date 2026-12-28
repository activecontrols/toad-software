#pragma once

#include "Arduino.h"

class SPI_Device {
public:
  SPI_Device(pin_size_t _cs);

  virtual uint8_t transact(uint8_t data) = 0;

  pin_size_t cs;
};

// note - storing a vector of reference wrappers allows the SPI_Bus to be globally initialized
// from an initializer_list of SPI_Devices - see sitl_hardware.h for examples.
class SPI_Bus {
public:
  SPI_Bus(pin_size_t _mosi, pin_size_t _miso, pin_size_t _sclk,
          std::initializer_list<std::reference_wrapper<SPI_Device>> _devices);

  uint8_t transfer(uint8_t data);

  pin_size_t mosi;
  pin_size_t miso;
  pin_size_t sclk;
  std::vector<std::reference_wrapper<SPI_Device>> devices;
};
