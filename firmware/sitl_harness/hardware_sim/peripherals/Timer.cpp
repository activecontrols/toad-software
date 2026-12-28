#include "Arduino.h"
#include "minicoro.h"

// TODO SITL - implement all of these!
unsigned long millis(void) {
  return 0;
}

unsigned long micros(void) {
  return 0;
}

void delay(unsigned long ms) {
  mco_yield(mco_running());
  return;
}

void delayMicroseconds(unsigned int us) {
  mco_yield(mco_running());
  return;
}