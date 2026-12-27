#include "SPI.h"

SPIClass::SPIClass(pin_size_t mosi, pin_size_t miso, pin_size_t sclk) {}

uint8_t SPIClass::transfer(uint8_t data) {}
uint16_t SPIClass::transfer16(uint16_t data) {}
void SPIClass::transfer(void *buf, size_t count) {}

void SPIClass::usingInterrupt(int interruptNumber) {}
void SPIClass::notUsingInterrupt(int interruptNumber) {}
void SPIClass::beginTransaction(SPISettings settings) {}
void SPIClass::endTransaction(void) {}

void SPIClass::attachInterrupt() {}
void SPIClass::detachInterrupt() {}

void SPIClass::begin() {}
void SPIClass::end() {}
