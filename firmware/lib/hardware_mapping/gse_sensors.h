#pragma once

#include "stdint.h"

struct gse_pressure_readings_t {
  // All readings in PSIA
  float GSE_PT_N2_01;       // Fill K-Bottles / upstream of Haskel boost pump (PT-N2-01)
  float GSE_PT_O2_01;       // LOX Dewar supply line (PT-O2-01)
  float GSE_PT_N2_02;       // Boost pump / orifice downstream line upstream of BV-N2-01 (PT-N2-02)
  float GSE_PT_N2_03;       // N2 Service Manifold pressure downstream of RG-N2-01 (PT-N2-03)
  float GSE_PT_O2_Dewar;    // LOX Dewar ullage pressure (PT-DEWAR)
  float GSE_PT_N2_FillLine; // N2 Fill line pressure downstream of BV-N2-01
  float GSE_PT_O2_FillLine; // LOX Fill line pressure downstream of BV-O2-01
};

struct gse_temperature_readings_t {
  // All readings in K
  float GSE_TC_O2_01; // LOX supply line TC upstream of BV-O2-01
};
