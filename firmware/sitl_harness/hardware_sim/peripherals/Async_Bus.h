#pragma once

#include "Arduino.h"
#include "api/CanMsg.h"
#include "queue"

template <typename msg_t> class Async_Bus {
public:
  Async_Bus(pin_size_t _rx, pin_size_t _tx) : rx(_rx), tx(_tx) {};
  std::queue<msg_t> tx_data; // data TXed by STM32
  std::queue<msg_t> rx_data; // data RXed by STM32
  pin_size_t rx;
  pin_size_t tx;
};

using UART_Bus = Async_Bus<char>;
using CAN_Bus = Async_Bus<CanMsg>;
