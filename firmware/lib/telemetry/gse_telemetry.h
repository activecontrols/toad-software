#pragma once

#include "gse_sensors.h"
#include "gse_valves.h"

struct gse_telemetry_t {
  gse_pressure_readings_t pts;
  gse_temperature_readings_t tcs;
  uint32_t valve_states;        // Bits 0..6 match enum gse_valve_id (1 = VALVE_OPEN)
  float n2_kbottle_fill;        // [0..1] Fill K-Bottles bank
  float lox_dewar_fill;         // [0..1] LOX Dewar
  float n2_service_bottle_fill; // [0..1] Service K-Bottles bank
};
