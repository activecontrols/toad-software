#include "Arduino.h"
#include "sitl_hardware.h"

// no-op - we always assume pins are in the correct mode
void pinMode(pin_size_t pinNumber, PinMode pinMode) {}

void digitalWrite(pin_size_t pinNumber, PinStatus status) {
  SITL_Hardware::gpio_pin_status[pinNumber] = status;
}

void analogWrite(pin_size_t pinNumber, int value) {
  // TODO SITL - implement
}

// no-op
void analogWriteResolution(int res) {}

// no-op
void analogWriteFrequency(uint32_t freq) {}