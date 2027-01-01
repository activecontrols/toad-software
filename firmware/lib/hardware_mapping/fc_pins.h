#pragma once

#include <Arduino.h>

// UARTS
// Primary serial output (UART5)
#define PIN_HW_COMM_SERIAL_RX PB12
#define PIN_HW_COMM_SERIAL_TX PB13

// Fallback serial output (UART3)
#define PIN_HW_FALLBACK_SERIAL_RX PB11
#define PIN_HW_FALLBACK_SERIAL_TX PB10

// FDCAN
#define PIN_CAN_EC_RX PH14
#define PIN_CAN_EC_TX PH13