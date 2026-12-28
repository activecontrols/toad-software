#include "SPI_Device.h"
#include "sitl_hardware.h"

SPI_Device::SPI_Device(pin_size_t _cs) : cs(_cs) {};

SPI_Bus::SPI_Bus(pin_size_t _mosi, pin_size_t _miso, pin_size_t _sclk,
                 std::initializer_list<std::reference_wrapper<SPI_Device>> _devices)
    : mosi(_mosi), miso(_miso), sclk(_sclk), devices(_devices) {};

uint8_t SPI_Bus::transfer(uint8_t data) {
  for (SPI_Device &dev : devices) {
    if (SITL_Hardware::gpio_pin_status[dev.cs] == LOW) {
      return dev.transact(data);
    }
  }

  ::printf("Failed to find SPI device with low CS on bus with mosi=%d, miso=%d, sclk=%d.\n", mosi, miso, sclk);
  abort();
}
