#pragma once

#include "Async_Bus.h"

struct FDCAN_HandleTypeDef {
  pin_size_t rx;
  pin_size_t tx;
  CAN_Bus *bus;
};