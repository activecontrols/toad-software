#pragma once

#include "SPI_Device.h"

class ADS131M02_Sim : public SPI_Device {
public:
  ADS131M02_Sim(pin_size_t _cs, float _pt0_slope, float _pt0_offset, float _pt1_slope, float _pt1_offset);
  uint8_t transact(uint8_t data) override;
  void update(float pt0, float pt1);

protected:
  void update_frame();

  float pt0_slope;
  float pt0_offset;
  float pt1_slope;
  float pt1_offset;

  uint32_t status_reg;
  uint32_t ch0_adc_counts;
  uint32_t ch1_adc_counts;

  uint8_t byte_idx;
  uint8_t frame[12];
};