#pragma once

#include "SPI_Device.h"

class ADS131M02_Sim : public SPI_Device {
public:
  ADS131M02_Sim(pin_size_t _cs);
  uint8_t transact(uint8_t data) override;

protected:
  void update_frame();

  uint32_t status_reg;
  uint32_t ch0_adc_counts;
  uint32_t ch1_adc_counts;

  uint8_t byte_idx;
  uint8_t frame[12];
};