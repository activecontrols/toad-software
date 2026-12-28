#pragma once

#include "SPI_Device.h"

class MAX31856_Sim : public SPI_Device {
public:
  MAX31856_Sim(pin_size_t _cs);
  uint8_t transact(uint8_t data) override;
};