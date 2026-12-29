#include "FlightRadio.h"

#include "sitl_hardware.h"
#include "sitl_platform.h"
#include "stdio.h"

#define FLIGHT_RADIO_RX_PORT 8000 // rx from localhost::9000
#define FLIGHT_RADIO_TX_PORT 8001 // tx to localhost::9001

namespace FlightRadio {
void flight_radio_task(mco_coro *co) {
  UDP_Socket::socket_handle_t sock = UDP_Socket::open_socket(FLIGHT_RADIO_RX_PORT);

  while (true) {
    // Receive UDP datagram
    char buffer[1024];
    int received = UDP_Socket::read_socket(sock, buffer, sizeof(buffer));

    if (received > 0) {
      for (int i = 0; i < received; i++)
        SITL_Hardware::UART_USB.rx_data.push(buffer[i]);
    }

    int send_pos = 0;
    while (SITL_Hardware::UART_USB.tx_data.size() > 0) {
      buffer[send_pos] = SITL_Hardware::UART_USB.tx_data.front();
      send_pos += 1;
      SITL_Hardware::UART_USB.tx_data.pop();

      if (send_pos == sizeof(buffer)) {
        UDP_Socket::send_socket(sock, buffer, sizeof(buffer), FLIGHT_RADIO_TX_PORT);
        send_pos = 0;
      }
    }

    if (send_pos > 0) {
      UDP_Socket::send_socket(sock, buffer, send_pos, FLIGHT_RADIO_TX_PORT);
    }
    mco_yield(mco_running());
  }
}
} // namespace FlightRadio