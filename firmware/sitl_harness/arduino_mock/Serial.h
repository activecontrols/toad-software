#pragma once

#include "Async_Bus.h"
#include "api/HardwareSerial.h"

class HardwareSerialMock : public HardwareSerial {
public:
  void begin(unsigned long);
  void begin(unsigned long baudrate, uint16_t config);
  void end();
  int available(void);
  int peek(void);
  int read(void);
  void flush(void);
  size_t write(uint8_t);
  using Print::write; // pull in write(str) and write(buf, size) from Print
  operator bool();

protected:
  pin_size_t rx;
  pin_size_t tx;
  UART_Bus *bus = nullptr;
};

class Uart : public HardwareSerialMock {
public:
  Uart(pin_size_t _rx, pin_size_t _tx);
};

class USBSerial : public HardwareSerialMock {
public:
  USBSerial();
};
