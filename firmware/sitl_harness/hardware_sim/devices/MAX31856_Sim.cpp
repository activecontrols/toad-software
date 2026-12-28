#include "MAX31856_Sim.h"

MAX31856_Sim::MAX31856_Sim(pin_size_t _cs) : SPI_Device(_cs) {}

uint8_t MAX31856_Sim::transact(uint8_t data) {
  return 0xC0;
}