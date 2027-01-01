#include "Arduino.h"
#include "CANBusLinker.h"
#include "FlightRadio.h"
#include "sitl_hardware.h"
#include "sitl_platform.h"
#include "stdio.h"

#define MINICORO_IMPL
#include "minicoro.h"

void stm32_task(mco_coro *co) {
  setup();

  while (true) {
    loop();
  }
}

#define FC_SENSOR_INPUT_PORT 8002 // rx from localhost::8002
#define EC_SENSOR_INPUT_PORT 8004 // rx from localhost::8004

void fc_sim_update_task(mco_coro *co) {
  UDP_Socket::socket_handle_t sock = UDP_Socket::open_socket(FC_SENSOR_INPUT_PORT);
  FlightRadio::init();
  CANBusLinker::init();

  while (true) {
    mco_yield(mco_running());

    FlightRadio::periodic();
    CANBusLinker::periodic();

    // // check for UDP packet
    // // Receive UDP datagram
    // SITL_sensors_t ss;
    // int received = UDP_Socket::read_socket(sock, (char *)&ss, sizeof(SITL_sensors_t));

    // if (received > 0) {
    //   if (received == sizeof(SITL_sensors_t)) {
    //     SITL_Hardware::PT_Board_1_2.update(ss.pts.PT_1, ss.pts.PT_2);
    //     SITL_Hardware::PT_Board_3_4.update(ss.pts.PT_3, ss.pts.PT_4);
    //     SITL_Hardware::PT_Board_5_6.update(ss.pts.PT_5, ss.pts.PT_6);
    //     SITL_Hardware::PT_Board_7_8.update(ss.pts.PT_7, ss.pts.PT_8);
    //     SITL_Hardware::PT_Board_9_10.update(ss.pts.PT_9, ss.pts.PT_10);
    //     SITL_Hardware::PT_Board_11_12.update(ss.pts.PT_11, ss.pts.PT_12);
    //   } else {
    //     printf("SITL recieved sensor packet with size=%d, expected size=%d.\n", received, sizeof(SITL_sensors_t));
    //   }
    // }
  }
}

void ec_sim_update_task(mco_coro *co) {
  UDP_Socket::socket_handle_t sock = UDP_Socket::open_socket(EC_SENSOR_INPUT_PORT);
  CANBusLinker::init();

  while (true) {
    mco_yield(mco_running());

    CANBusLinker::periodic();

    struct SITL_sensors_t {
      pressure_readings_t pts;
    };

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

#ifdef TOAD_FLIGHT_CONTROLLER_ONLY
#define sim_update_task fc_sim_update_task
#endif

#ifdef TOAD_ENGINE_CONTROLLER_ONLY
#define sim_update_task ec_sim_update_task
#endif

int sitl_entry() {
  UDP_Socket::init();

  mco_desc desc_stm32_coro = mco_desc_init(stm32_task, 0);
  mco_desc desc_sim_coro = mco_desc_init(sim_update_task, 0);

  mco_coro *stm32_coro;
  if (mco_create(&stm32_coro, &desc_stm32_coro) != MCO_SUCCESS) {
    printf("Failed to create STM32 coro.");
    return 1;
  }

  mco_coro *sim_coro;
  if (mco_create(&sim_coro, &desc_sim_coro) != MCO_SUCCESS) {
    printf("Failed to create sim coro.");
    return 1;
  }

  while (true) {
    mco_resume(stm32_coro);
    mco_resume(sim_coro);
  }

  mco_destroy(stm32_coro);
  mco_destroy(sim_coro);

  UDP_Socket::cleanup();

  return 0;
}