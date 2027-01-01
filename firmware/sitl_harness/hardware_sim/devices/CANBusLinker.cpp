#include "CANBusLinker.h"

#include "sitl_hardware.h"
#include "sitl_platform.h"
#include "stdio.h"

#ifdef TOAD_FLIGHT_CONTROLLER_ONLY
#define CAN_TX_PORT 8006
#define CAN_RX_PORT 8007
#define CAN_BUS SITL_Hardware::FDCAN1
#endif

#ifdef TOAD_ENGINE_CONTROLLER_ONLY
#define CAN_TX_PORT 8007
#define CAN_RX_PORT 8006
#define CAN_BUS SITL_Hardware::FDCAN1
#endif

namespace CANBusLinker {

UDP_Socket::socket_handle_t sock;

void init() {
  sock = UDP_Socket::open_socket(CAN_RX_PORT);
}

void periodic() {
  // Drain incoming messages and push onto CAN bus
  while (true) {
    arduino::CanMsg msg;
    int received = UDP_Socket::read_socket(sock, (char *)&msg, sizeof(msg));
    if (received == sizeof(msg)) {
      CAN_BUS.rx_data.push(msg);
    } else {
      break;
    }
  }

  while (CAN_BUS.tx_data.size() > 0) {
    UDP_Socket::send_socket(sock, (char *)&CAN_BUS.tx_data.front(), sizeof(arduino::CanMsg), CAN_TX_PORT);
    CAN_BUS.tx_data.pop();
  }
}

} // namespace CANBusLinker