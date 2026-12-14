#pragma once

#include "ec_valves.h"

// Canonical LILYPAD GSE + QD Valve IDs
// Bit convention: 1 = VALVE_OPEN (or QD CONNECTED), 0 = VALVE_CLOSE (or QD DISCONNECTED)
enum gse_valve_id {
  GSE_BV_N2_01, // NC: N2 Fill Isolation Ball Valve
  GSE_BV_N2_02, // NO: N2 Fill Line Vent Ball Valve
  GSE_NV_N2_01, // Behind-panel N2 Bleed/Vent Needle Valve
  GSE_MV_N2_01, // Manual N2 Service Purge Valve (feeds CK-N2-01 -> LOX Fill Line)
  GSE_BV_O2_01, // NC: LOX Fill Isolation Ball Valve
  GSE_BV_O2_02, // NO: LOX Fill Line Vent Ball Valve
  QD_N2_01,     // N2 Quick Disconnect (VALVE_OPEN = Connected, VALVE_CLOSE = Disconnected)
  QD_O2_01,     // LOX Quick Disconnect (VALVE_OPEN = Connected, VALVE_CLOSE = Disconnected)
  NUM_GSE_VALVES
};

// Default GSE Valve Positions (aligned with LILYPAD_P&ID_gmojena.jpg)
#define GSE_BV_N2_01_default VALVE_CLOSE
#define GSE_BV_N2_02_default VALVE_OPEN
#define GSE_NV_N2_01_default VALVE_CLOSE
#define GSE_MV_N2_01_default VALVE_CLOSE
#define GSE_BV_O2_01_default VALVE_CLOSE
#define GSE_BV_O2_02_default VALVE_OPEN
#define QD_N2_01_default VALVE_OPEN
#define QD_O2_01_default VALVE_OPEN
