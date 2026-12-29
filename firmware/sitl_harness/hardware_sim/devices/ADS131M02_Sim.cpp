#include "ADS131M02_Sim.h"

ADS131M02_Sim::ADS131M02_Sim(pin_size_t _cs, float _pt0_slope, float _pt0_offset, float _pt1_slope, float _pt1_offset)
    : SPI_Device(_cs), pt0_slope(_pt0_slope), pt0_offset(_pt0_offset), pt1_slope(_pt1_slope), pt1_offset(_pt1_offset) {
  status_reg = 0;
  ch0_adc_counts = 0;
  ch1_adc_counts = 0;
  byte_idx = 0;

  update_frame();
}

uint8_t ADS131M02_Sim::transact(uint8_t data) {
  uint8_t ret_val = frame[byte_idx];
  byte_idx++;
  byte_idx %= 12;
  return ret_val;
}

calculate_crc(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; ++i) {
    crc ^= (static_cast<uint16_t>(data[i]) << 8);
    for (int j = 0; j < 8; ++j) {
      if (crc & 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

void ADS131M02_Sim::update_frame() {
  // Word 0: Status Register (24 bits)
  frame[0] = static_cast<uint8_t>((status_reg >> 16) & 0xFF);
  frame[1] = static_cast<uint8_t>((status_reg >> 8) & 0xFF);
  frame[2] = static_cast<uint8_t>((status_reg >> 0) & 0xFF);

  // Word 1: Channel 0 24-bit value
  uint32_t ch0_u = static_cast<uint32_t>(ch0_adc_counts) & 0x00FFFFFF;
  frame[3] = static_cast<uint8_t>((ch0_u >> 16) & 0xFF);
  frame[4] = static_cast<uint8_t>((ch0_u >> 8) & 0xFF);
  frame[5] = static_cast<uint8_t>((ch0_u >> 0) & 0xFF);

  // Word 2: Channel 1 24-bit value
  uint32_t ch1_u = static_cast<uint32_t>(ch1_adc_counts) & 0x00FFFFFF;
  frame[6] = static_cast<uint8_t>((ch1_u >> 16) & 0xFF);
  frame[7] = static_cast<uint8_t>((ch1_u >> 8) & 0xFF);
  frame[8] = static_cast<uint8_t>((ch1_u >> 0) & 0xFF);

  // Word 3: CRC word (bytes 9..11: 0x00, crc_msb, crc_lsb)
  uint16_t crc = calculate_crc(frame, 9);
  frame[9] = static_cast<uint8_t>((crc >> 8) & 0xFF);
  frame[10] = static_cast<uint8_t>(crc & 0xFF);
  frame[11] = 0x00;
}

// inverse of PressureSensors.cpp::convert_reading_to_psi
uint32_t psi_to_counts(float psi, float slope, float offset) {
  return static_cast<uint32_t>((psi - offset) * (1 << 24) / (2.4f * 3.09f * slope));
}

void ADS131M02_Sim::update(float pt0, float pt1) {
  ch0_adc_counts = psi_to_counts(pt0, pt0_slope, pt0_offset);
  ch1_adc_counts = psi_to_counts(pt1, pt1_slope, pt1_offset);
  update_frame();
}
