#pragma once

#include "ec_valves.h"

// Canonical LILYPAD GSE Valve IDs
// Bit convention: 1 = VALVE_OPEN, 0 = VALVE_CLOSE
enum gse_valve_id {
  GSE_BV_N2_01, // NC: N2 Fill Isolation Ball Valve
  GSE_BV_N2_02, // NO: N2 Fill Line Vent Ball Valve
  GSE_SV_N2_01, // NC: Haskel N2 Boost Pump Air-Drive Solenoid
  GSE_SV_N2_02, // NC: Pneumatic Piston QD Release (VALVE_CLOSE = QDs connected, VALVE_OPEN = QDs disconnected)
  GSE_MV_N2_01, // Manual N2 Service Purge Valve (feeds CK-N2-01 -> LOX Fill Line)
  GSE_BV_O2_01, // NC: LOX Fill Isolation Ball Valve
  GSE_BV_O2_02, // NO: LOX Fill Line Vent Ball Valve
  NUM_GSE_VALVES
};

// Default GSE Valve Positions
#define GSE_BV_N2_01_default VALVE_CLOSE
#define GSE_BV_N2_02_default VALVE_OPEN
#define GSE_SV_N2_01_default VALVE_CLOSE
#define GSE_SV_N2_02_default VALVE_CLOSE
#define GSE_MV_N2_01_default VALVE_CLOSE
#define GSE_BV_O2_01_default VALVE_CLOSE
#define GSE_BV_O2_02_default VALVE_OPEN
