#include "Arduino.h"
#include "FlightRadio.h"
#include "sitl_hardware.h"
#include "sitl_platform.h"
#include "stdio.h"

#define MINICORO_IMPL
#include "minicoro.h"

void ec_task(mco_coro *co) {
  setup();

  for (char c : "print_pt\n") {
    SITL_Hardware::UART_USB.rx_data.push(c);
  }

  while (true) {
    loop();
  }
}

int sitl_entry() {
  UDP_Socket::init();

  mco_desc desc_ec_coro = mco_desc_init(ec_task, 0);
  mco_desc desc_serial_coro = mco_desc_init(FlightRadio::flight_radio_coro, 0);

  mco_coro *ec_coro;
  if (mco_create(&ec_coro, &desc_ec_coro) != MCO_SUCCESS) {
    printf("Failed to create EC coro.");
    return 1;
  }

  mco_coro *serial_coro;
  if (mco_create(&serial_coro, &desc_serial_coro) != MCO_SUCCESS) {
    printf("Failed to create Serial coro.");
    return 1;
  }

  bool done = false;
  while (!done) {
    mco_resume(ec_coro);
    if (mco_status(ec_coro) == MCO_DEAD) {
      done = true;
    }
    mco_resume(serial_coro);
  }

  mco_destroy(ec_coro);
  mco_destroy(serial_coro);

  UDP_Socket::cleanup();

  return 0;
}