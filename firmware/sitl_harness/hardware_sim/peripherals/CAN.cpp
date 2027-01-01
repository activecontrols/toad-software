#include "fdcan_toad.h"
#include "minicoro.h"
#include "sitl_hardware.h"

CAN::CAN(uint32_t tx_pin, uint32_t rx_pin) {
  hfdcan.rx = rx_pin;
  hfdcan.tx = tx_pin;
}

// CAN::begin() never fails during SITL
bool CAN::begin(CanBitRate bit_rate) {
  for (CAN_Bus *bus_opt : SITL_Hardware::CANs) {
    if (bus_opt->rx == hfdcan.rx && bus_opt->tx == hfdcan.tx) {
      hfdcan.bus = bus_opt;
      return true;
    }
  }

  ::printf("Failed to find CAN bus with rx=%d and tx=%d.\n", hfdcan.rx, hfdcan.tx);
  abort();
}

size_t CAN::available(void) {
  mco_yield(mco_running()); // yield to give peripherals time to send us data
  return hfdcan.bus->rx_data.size();
}

// CAN::tx_free_count() always indicates free space in SITL
uint32_t CAN::tx_free_count(void) {
  return 1;
}

int CAN::write(arduino::CanMsg const &msg) {
  hfdcan.bus->tx_data.push(msg);
  return 1;
}

arduino::CanMsg CAN::read(void) {
  CanMsg msg = hfdcan.bus->rx_data.front();
  hfdcan.bus->rx_data.pop();
  return msg;
}

// no-op
void CAN::end(void) {}

// no-op
bool CAN::flush(uint32_t timeout_ms) {
  return true;
}

// don't care about these testing functions
void CAN::cmd_can_send_test() {}
void CAN::cmd_can_receive_test() {}
