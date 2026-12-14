#pragma once

#include "stdint.h"

struct gse_pressure_readings_t {
  // All readings in PSIA
  float GSE_PT_N2_01;       // N2 regulator downstream line (PT-N2-01)
  float GSE_PT_O2_01;       // LOX Dewar supply line (PT-O2-01)
  float GSE_PT_N2_KBottles; // K-Bottles supply pressure (PG-N2-01)
  float GSE_PT_N2_Service;  // N2 Service Manifold pressure (PG-N2-03)
  float GSE_PT_O2_Dewar;    // LOX Dewar ullage pressure
  float GSE_PT_N2_FillLine; // N2 Fill line pressure downstream of BV-N2-01
  float GSE_PT_O2_FillLine; // LOX Fill line pressure downstream of BV-O2-01
};

struct gse_temperature_readings_t {
  // All readings in K
  float GSE_TC_O2_01; // LOX supply line TC upstream of BV-O2-01
};
