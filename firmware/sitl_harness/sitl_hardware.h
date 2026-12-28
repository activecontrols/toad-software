#include "Arduino.h"
#include "Async_Bus.h"
#include "ec_pins.h"
#include <array>

namespace SITL_Hardware {
inline UART_Bus UART_USB(0, 0);
inline UART_Bus UART2(PIN_RS485_2_RX, PIN_RS485_2_TX);                       // UART for RS485
inline UART_Bus UART3(PIN_HW_FALLBACK_SERIAL_RX, PIN_HW_FALLBACK_SERIAL_TX); // UART to G4
inline UART_Bus UART5(PIN_HW_COMM_SERIAL_RX, PIN_HW_COMM_SERIAL_TX);         // radio UART
inline UART_Bus UART6(PIN_RS485_6_RX, PIN_RS485_6_TX);                       // UART for RS485

inline std::array UARTs = {&UART_USB, &UART2, &UART3, &UART5, &UART6};

inline CAN_Bus FDCAN1(PIN_CAN_FC_RX, PIN_CAN_FC_TX);
inline CAN_Bus FDCAN2(PIN_CAN_TVC_RX, PIN_CAN_TVC_TX);

inline std::array CANs = {&FDCAN1, &FDCAN2};
} // namespace SITL_Hardware