#include "Arduino.h"
#include "stdio.h"

Uart::Uart(pin_size_t rx, pin_size_t tx) {
  // TODO SITL - grab UART bus based on pins
}

USBSerial::USBSerial() {
  // TODO SITL - grab USB bus based on pins
}

void HardwareSerialMock::begin(unsigned long baudrate) {
  begin(baudrate, SERIAL_8N1);
}

// no-ops
void HardwareSerialMock::begin(unsigned long baudrate, uint16_t config) {}
void HardwareSerialMock::end() {}

int HardwareSerialMock::available() {
  // TODO SITL - implement
  return 0;
}

int HardwareSerialMock::peek(void) {
  // TODO SITL - implement
  return 0;
}

int HardwareSerialMock::read(void) {
  // TODO SITL - implement
  return 0;
}

// no-op
void HardwareSerialMock::flush(void) {}

size_t HardwareSerialMock::write(uint8_t c) {
  ::printf("%c", c); // TODO SITL - implement
  return 1;
}

// always return true (as if UART is ok)
HardwareSerialMock::operator bool() {
  return true;
}