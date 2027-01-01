#include <Arduino.h>

#include "CommandRouter.h"
#include "CommsSerial.h"
#include "ErrorCounters.h"
#include "fc_pins.h"
#include "fdcan_toad.h"
#include "toad_telemetry.h"

// shared interfaces
CommsSerial_t<USBSerial> USB_CommsSerial;
CommsSerial_t<Uart> HW_CommsSerial(PIN_HW_COMM_SERIAL_RX, PIN_HW_COMM_SERIAL_TX);
CommsSerial_t<Uart> HW_FallbackSerial(PIN_HW_FALLBACK_SERIAL_RX, PIN_HW_FALLBACK_SERIAL_TX);

CAN can_ec(PIN_CAN_EC_TX, PIN_CAN_EC_RX);

bool kill_flag;
bool arm_flag;
void flight_loop();
bool can_begin(void);

void setup() {
  // All shared interfaces are begun here.

  // Use same baud rate on all Comm Serials for consistency.
  USB_CommsSerial.begin(RADIO_BAUD);
  HW_CommsSerial.begin(RADIO_BAUD);
  HW_FallbackSerial.begin(RADIO_BAUD);

  delay(3000);

  CommsSerial.println("Flight Controller Started!");
  HW_FallbackSerial.println("Flight Controller Started! [Fallback Serial]");

  ErrorCounters::begin();
  CommandRouter::begin();

  bool all_modules_ok = true;

  all_modules_ok &= can_begin();

  if (!all_modules_ok) {
    while (true) {
      CommsSerial.println("At least one module failed to begin(), see errors above.");
      HW_FallbackSerial.println("At least one module failed to begin(). [Fallback Serial]");
      delay(5000);
    }
  }

  CommandRouter::add(flight_loop, "start_flight_loop");
  CommandRouter::add_flag(&kill_flag, "k", "terminate the flight loop early");
  CommandRouter::add_flag(&arm_flag, "arm", "start following a trajectory");
}

void loop() {
  while (CommsSerial.available()) {
    CommandRouter::receive_byte(CommsSerial.read());
  }

  if (can_ec.available()) {
    CanMsg msg = can_ec.read();
    CommsSerial.printf("Got msg with len=%d from EC.\n", msg.data_length);
  }
}

struct flight_frame_t {
  gnc_telemetry_t gnc;
  ec_telemetry_t ec;
};

#define TELEMETRY_INTERVAL_US 100000

void flight_loop() {
  kill_flag = false;
  arm_flag = false;

  // TODO - preflight checks

  // TODO - reset sensors and outputs

  unsigned long last_telemetry = micros();
  unsigned long last_loop_us = micros();
  while (true) {
    while (CommsSerial.available()) {
      CommandRouter::receive_byte(CommsSerial.read());
    }

    if (kill_flag) {
      break;
    }

    // INPUT
    // TODO this

    // RUN CONTROLLER
    // TODO this

    // OUTPUT - only if armed
    if (arm_flag) {
      // TODO this
    }

    if (micros() - last_telemetry > TELEMETRY_INTERVAL_US) {
      last_telemetry = micros();
      flight_frame_t ff;
      // TODO - build this up with data from EC as well
      CommandRouter::send_command("tr", ff);
    }

    // target 1KHz flight loop
    unsigned long now_loop_us = micros();
    unsigned long delta = now_loop_us - last_loop_us;

    if (delta < 1000UL) {
      delayMicroseconds(1000UL - delta);
    }

    last_loop_us = now_loop_us;
  }

  // TODO - send stop to EC
}

/* Platform-dependent can_begin(); because fdcan lib is used by multiple platforms, it's best to keep platform-dependent
 * init here */
bool can_begin(void) {
  bool is_ok = true;

  is_ok &= can_ec.begin(CanBitRate::BR_500k);

  if (is_ok) {
    CommandRouter::add([]() { can_ec.cmd_can_send_test(); }, "can_fc_send_test");
    CommandRouter::add([]() { can_ec.cmd_can_receive_test(); }, "can_fc_receive_test");
  }

  return is_ok;
}