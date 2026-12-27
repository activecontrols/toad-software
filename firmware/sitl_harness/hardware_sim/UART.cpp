#include "Arduino.h"

Uart::Uart(pin_size_t rx, pin_size_t tx) {}

USBSerial::USBSerial() {}

void HardwareSerialMock::begin(unsigned long) {}

void HardwareSerialMock::begin(unsigned long baudrate, uint16_t config) {}

void HardwareSerialMock::end() {}

int HardwareSerialMock::available() {}

int HardwareSerialMock::peek(void) {}

int HardwareSerialMock::read(void) {}

void HardwareSerialMock::flush(void) {}

size_t HardwareSerialMock::write(uint8_t) {}

HardwareSerialMock::operator bool() {}