#include "fdcan_toad.h"

CAN::CAN(uint32_t tx_pin, uint32_t rx_pin) {}

bool CAN::begin(CanBitRate bit_rate) {}

size_t CAN::available(void) {}

uint32_t CAN::tx_free_count(void) {}

int CAN::write(arduino::CanMsg const &msg) {}

arduino::CanMsg CAN::read(void) {}

void CAN::end(void) {}

bool CAN::flush(uint32_t timeout_ms) {}

// don't care about these testing functions
void CAN::cmd_can_send_test() {}
void CAN::cmd_can_receive_test() {}
