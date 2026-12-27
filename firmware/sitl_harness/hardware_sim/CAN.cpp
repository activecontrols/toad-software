#include "fdcan_toad.h"

CAN::CAN(uint32_t tx_pin, uint32_t rx_pin) {
  // TODO SITL - grab CAN bus based on pins
}

// CAN::begin() never fails during SITL
bool CAN::begin(CanBitRate bit_rate) {
  return true;
}

size_t CAN::available(void) {
  return 0; // TODO SITL - implement
}

// CAN::tx_free_count() always indicates free space in SITL
uint32_t CAN::tx_free_count(void) {
  return 1;
}

int CAN::write(arduino::CanMsg const &msg) {
  return 0; // TODO SITL - implement
}

arduino::CanMsg CAN::read(void) {
  CanMsg msg;
  return msg; // TODO SITL - implement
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
