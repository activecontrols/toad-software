#pragma once

#include "gse_sensors.h"
#include "gse_valves.h"

struct gse_telemetry_t {
  gse_pressure_readings_t pts;
  gse_temperature_readings_t tcs;
  uint32_t valve_states; // Bits 0..5 match enum gse_valve_id (1 = VALVE_OPEN)
  float n2_kbottle_fill; // [0..1]
  float lox_dewar_fill;  // [0..1]
  float rg_n2_01_set_psi;
};
