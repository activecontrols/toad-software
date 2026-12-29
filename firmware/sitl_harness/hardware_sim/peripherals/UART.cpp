#include "Arduino.h"
#include "minicoro.h"
#include "sitl_hardware.h"
#include "stdio.h"

Uart::Uart(pin_size_t _rx, pin_size_t _tx) {
  rx = _rx;
  tx = _tx;
}

USBSerial::USBSerial() {
  rx = 0;
  tx = 0;
}

void HardwareSerialMock::begin(unsigned long baudrate) {
  begin(baudrate, SERIAL_8N1);
}

// no-ops
void HardwareSerialMock::begin(unsigned long baudrate, uint16_t config) {
  for (UART_Bus *bus_opt : SITL_Hardware::UARTs) {
    if (bus_opt->rx == rx && bus_opt->tx == tx) {
      bus = bus_opt;
      return;
    }
  }

  ::printf("Failed to find UART bus with rx=%d and tx=%d.\n", rx, tx);
  abort();
}

void HardwareSerialMock::end() {}

int HardwareSerialMock::available() {
  mco_yield(mco_running()); // yield to give peripherals time to send us data
  return bus->rx_data.size();
}

int HardwareSerialMock::peek(void) {
  return bus->rx_data.front();
}

int HardwareSerialMock::read(void) {
  int c = bus->rx_data.front();
  bus->rx_data.pop();
  return c;
}

// no-op
void HardwareSerialMock::flush(void) {}

size_t HardwareSerialMock::write(uint8_t c) {
  bus->tx_data.push(c);
  return 1;
}

// always return true (as if UART is ok)
HardwareSerialMock::operator bool() {
  return true;
}