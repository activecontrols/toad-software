#include "Arduino.h"

// no-op - we always assume pins are in the correct mode
void pinMode(pin_size_t pinNumber, PinMode pinMode) {}

void digitalWrite(pin_size_t pinNumber, PinStatus status) {
  // TODO SITL - implement
}

void analogWrite(pin_size_t pinNumber, int value) {
  // TODO SITL - implement
}

// no-op
void analogWriteResolution(int res) {}

// no-op
void analogWriteFrequency(uint32_t freq) {}