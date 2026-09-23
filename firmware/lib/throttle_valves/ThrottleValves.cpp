#include "ThrottleValves.h"
#include "ec_pins.h"
#include "toad_can_bus.h"

#define ENCODER_UPDATE_INTERVAL_MS 5
static uint32_t csv_time_start_ms = 0U;

// Encoder RS-485 address, identical for fu and ox because they're on different lines
constexpr int ENCODER_ID = 0x54;

// Wraps angle in degrees to [-180, 180] using fmod
static float wrapAngleDeg(float angle) {
  angle = std::fmod(angle + 180.0, 360.0);
  if (angle < 0.0) {
    angle += 360.0;
  }
  return angle - 180.0;
}

static float clamp(float a, float minimum, float maximum) {
  if (a < minimum)
    a = minimum;
  else if (a > maximum)
    a = maximum;

  return a;
}

void ThrottleValve::begin() {
  motor.begin();
  encoder.begin();
}

void ThrottleValve::stop() {
  // TODO - do additional logic for enabling/disabling breaking, estop vs normal stop, etc.?
  motor.set_speed(0);
  mode = VALVE_MOVEMENT_MODE_STOPPED;
}

// TODO - if this turns the motor on, make sure we don't leave it on by mistake!
// could use heartbeat to solve
// TODO - PID controller logic
void ThrottleValve::set_position(float angle) {
  target_angle = angle;
  mode = VALVE_MOVEMENT_MODE_POSITION;
}

void ThrottleValve::set_speed(int16_t speed) {
  motor.set_speed(speed);
  mode = VALVE_MOVEMENT_MODE_CONSTANT_SPEED;
}

bool ThrottleValve::read_position(float *pos) {
  float new_pos = 0.0f;
  if (encoder.read_pos(&new_pos) == false) {
    return false;
  }

  *pos = 360.0f - new_pos * 360.0f;
  return true;
}

bool ThrottleValve::zero_encoder() {
  return encoder.zero();
}

void ThrottleValve::update(bool log_csv) {
  if (log_csv)
    log_csv_sticky = true;

  // no control system to update in these two cases
  if (mode == VALVE_MOVEMENT_MODE_STOPPED)
    return;
  if (mode == VALVE_MOVEMENT_MODE_CONSTANT_SPEED)
    return;

  if (millis() - last_update_ms < ENCODER_UPDATE_INTERVAL_MS)
    return;

  float current_angle = 0.0f;

  if (!read_position(&current_angle)) {
    last_update_ms = millis();
    return; // error occurred while trying to read encoder position
  }

  float error = wrapAngleDeg(target_angle - current_angle);
  float target_speed = error * K; // proportional controller

  // clamp target speed to safe values
  target_speed = clamp(target_speed, -300.0f, 300.0f);

  // prevent weird jitter
  if (std::fabs(error) < 0.4f)
    target_speed = 0;

  if (log_csv_sticky) {
    float now_time_s = (millis() - csv_time_start_ms) * 1e-3;
    log_csv_sticky = false;
    CommsSerial.printf("%.3f,%.2f,%.2f,%.2f,%.2f\n", now_time_s, error, target_speed, current_angle, target_angle);
  }

  motor.set_speed(target_speed, 250U);
  // motor.set_speed(target_speed, 50U);

  last_update_ms = millis();
  return;
}

namespace ThrottleValves {

// TODO - set encoder ID?
ThrottleValve ox_valve(CAN_ID_STEPPER_OX, ENC_OX_RS485_BUS, PIN_ENC_OX_SEL, 0);
ThrottleValve fu_valve(CAN_ID_STEPPER_FU, ENC_FU_RS485_BUS, PIN_ENC_FU_SEL, 0);

void print_angle(void) {
  float out = 0.0f;
  if (ox_valve.encoder.read_pos(&out)) {
    CommsSerial.printf("angle: %.2f\r\n", out * 360.0f);
  } else {
    CommsSerial.println("Angle read failed\r\n");
  }

  return;
}

// TODO - don't just return true here!
bool begin() {
  ox_valve.begin();
  fu_valve.begin();

  CommandRouter::add(set_position_cmd<ox_valve, true>, "set_ox_position");
  CommandRouter::add(set_speed_cmd<ox_valve, true>, "set_ox_speed");
  CommandRouter::add(get_position_cmd<ox_valve>, "get_ox_position");
  CommandRouter::add(stop_valve_cmd<ox_valve>, "stop_ox_valve");
  CommandRouter::add(zero_encoder_cmd<ox_valve>, "zero_ox_encoder");

  CommandRouter::add(set_position_cmd<fu_valve, false>, "set_fu_position");
  CommandRouter::add(set_speed_cmd<fu_valve, false>, "set_fu_speed");
  CommandRouter::add(get_position_cmd<fu_valve>, "get_fu_position");
  CommandRouter::add(stop_valve_cmd<fu_valve>, "stop_fu_valve");
  CommandRouter::add(zero_encoder_cmd<fu_valve>, "zero_fu_encoder");

  CommandRouter::add(motor_follow_profile_cmd, "motor_follow_profile");

  return true;
}

// Stop both throttle valve motors.
void stop() {
  ox_valve.stop();
  fu_valve.stop();
}

// Set target position of both valves.
void set_angles_ox_fu(float ox_angle, float fu_angle) {
  ox_valve.set_position(ox_angle);
  fu_valve.set_position(fu_angle);
}

void update(bool log_csv) {
  ox_valve.update(log_csv);
  fu_valve.update(log_csv);
}

} // namespace ThrottleValves