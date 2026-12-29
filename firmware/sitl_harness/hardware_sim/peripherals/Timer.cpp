#include "Arduino.h"
#include "minicoro.h"

#include <chrono>

// TODO SITL - use virtual clock from simulink
using clock_type = std::chrono::steady_clock;

static const auto start_time = clock_type::now();

unsigned long millis(void) {
  return static_cast<unsigned long>(
      std::chrono::duration_cast<std::chrono::milliseconds>(clock_type::now() - start_time).count());
}

unsigned long micros(void) {
  return static_cast<unsigned long>(
      std::chrono::duration_cast<std::chrono::microseconds>(clock_type::now() - start_time).count());
}

void delay(unsigned long ms) {
  const auto deadline = clock_type::now() + std::chrono::milliseconds(ms);

  while (clock_type::now() < deadline) {
    mco_yield(mco_running());
  }
}

void delayMicroseconds(unsigned int us) {
  const auto deadline = clock_type::now() + std::chrono::microseconds(us);

  while (clock_type::now() < deadline) {
    mco_yield(mco_running());
  }
}