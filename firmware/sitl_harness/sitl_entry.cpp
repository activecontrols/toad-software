#include "Arduino.h"
#include "FlightRadio.h"
#include "sitl_hardware.h"
#include "sitl_platform.h"
#include "stdio.h"

#define MINICORO_IMPL
#include "minicoro.h"

void ec_task(mco_coro *co) {
  setup();

  while (true) {
    loop();
  }
}

struct SITL_sensors_t {
  pressure_readings_t pts;
};

#define SENSOR_INPUT_PORT 8002 // rx from localhost::8002
void sensor_update_task(mco_coro *co) {
  UDP_Socket::socket_handle_t sock = UDP_Socket::open_socket(SENSOR_INPUT_PORT);

  while (true) {
    mco_yield(mco_running());

    // check for UDP packet
    // Receive UDP datagram
    SITL_sensors_t ss;
    int received = UDP_Socket::read_socket(sock, (char *)&ss, sizeof(SITL_sensors_t));

    if (received > 0) {
      if (received == sizeof(SITL_sensors_t)) {
        SITL_Hardware::PT_Board_1_2.update(ss.pts.PT_1, ss.pts.PT_2);
        SITL_Hardware::PT_Board_3_4.update(ss.pts.PT_3, ss.pts.PT_4);
        SITL_Hardware::PT_Board_5_6.update(ss.pts.PT_5, ss.pts.PT_6);
        SITL_Hardware::PT_Board_7_8.update(ss.pts.PT_7, ss.pts.PT_8);
        SITL_Hardware::PT_Board_9_10.update(ss.pts.PT_9, ss.pts.PT_10);
        SITL_Hardware::PT_Board_11_12.update(ss.pts.PT_11, ss.pts.PT_12);
      } else {
        printf("SITL recieved sensor packet with size=%d, expected size=%d.\n", received, sizeof(SITL_sensors_t));
      }
    }
  }
}

int sitl_entry() {
  UDP_Socket::init();

  mco_desc desc_ec_coro = mco_desc_init(ec_task, 0);
  mco_desc desc_serial_coro = mco_desc_init(FlightRadio::flight_radio_task, 0);
  mco_desc desc_sensor_coro = mco_desc_init(sensor_update_task, 0);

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

  mco_coro *sensor_update_coro;
  if (mco_create(&sensor_update_coro, &desc_sensor_coro) != MCO_SUCCESS) {
    printf("Failed to create sensor update coro.");
    return 1;
  }

  bool done = false;
  while (!done) {
    mco_resume(ec_coro);
    if (mco_status(ec_coro) == MCO_DEAD) {
      done = true;
    }
    mco_resume(serial_coro);
    mco_resume(sensor_update_coro);
  }

  mco_destroy(ec_coro);
  mco_destroy(serial_coro);

  UDP_Socket::cleanup();

  return 0;
}