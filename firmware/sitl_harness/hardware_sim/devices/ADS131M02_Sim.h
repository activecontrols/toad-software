#pragma once

#include "SPI_Device.h"

class ADS131M02_Sim : public SPI_Device {
public:
  ADS131M02_Sim(pin_size_t _cs);
  uint8_t transact(uint8_t data) override;
};