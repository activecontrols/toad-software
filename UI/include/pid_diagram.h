#pragma once
#include "ec_valves.h"
#include "flight_history.h"
#include "gse_valves.h"
#include "imgui.h"
#include <optional>

// Vehicle P&ID counts (validated by static_assert in UI/gen/pid_diagram.cpp)
#define NUMBER_OF_PID_ITEMS 17
#define NUMBER_OF_INSTRUMENTS 12
#define NUMBER_OF_PIPES 46
#define NUMBER_OF_VEHICLE_QDS 2

// LILYPAD GSE P&ID counts (validated by static_assert in UI/gen/gse_diagram.cpp)
#define NUMBER_OF_GSE_PID_ITEMS 6
#define NUMBER_OF_GSE_INSTRUMENTS 5
#define NUMBER_OF_GSE_PIPES 17

// Fluid line colors
#define PID_COLOR_O2 IM_COL32(0x19, 0xff, 0xff, 255)
#define PID_COLOR_FU IM_COL32(0xff, 0x36, 0x54, 255)
#define PID_COLOR_N2 IM_COL32(0x32, 0xff, 0x7d, 255)
#define PID_COLOR_N2_SVC IM_COL32(0xff, 0x8c, 0x00, 255) // Orange: 1/4" Nitrogen Service

#define PID_COLOR_VALVE_OPEN IM_COL32(0x32, 0xff, 0x32, 255)
#define PID_COLOR_VALVE_OPEN_EDGE IM_COL32(0x0a, 0x50, 0xa, 255)
#define PID_COLOR_VALVE_CLOSED IM_COL32(0xff, 0x32, 0x32, 255)
#define PID_COLOR_VALVE_CLOSED_EDGE IM_COL32(0x50, 0x0a, 0x0a, 255)
#define PID_COLOR_VALVE_HIGHLIGHT_EDGE IM_COL32(0xff, 0xff, 0xff, 255)
#define PID_COLOR_READOUT_BOX IM_COL32(0x11, 0x1f, 0x38, 255)
#define PID_COLOR_READOUT_BOX_TEXT IM_COL32(0x32, 0xff, 0x32, 255)
#define PID_COLOR_OUTLINE IM_COL32(255, 255, 255, 255)

// element config
#define VALVE_SIZE 30
#define TANK_WIDTH 125
#define TANK_HEIGHT 135
#define LARGE_NOZZEL_WIDTH 100
#define LARGE_NOZZEL_HEIGHT 200
#define SMALL_NOZZEL_WIDTH 25
#define SMALL_NOZZEL_LENGTH 50
#define REG_SIZE 20
#define CHECK_VALVE_SIZE 15
#define MANIFOLD_WIDTH 110
#define MANIFOLD_HEIGHT 60

namespace PID_Type {
enum PID_Type { Tank, Large_Nozzle, Small_Nozzle, Igniter, Reg, CheckValve, ManualValve, QD, Manifold };
}

namespace Instrument_Type {
enum Instrument_Type { PT, TC };
}

namespace Valve_Type {
enum Valve_Type { Solenoid, Ball, Manual, Needle, QD };
}

struct PID_Item {
  PID_Type::PID_Type pid_type;
  const char *name;
  ImVec2 location;
  char orientation; // item specific render data
};

struct PID_Valve {
  Valve_Type::Valve_Type valve_type;
  const char *name;
  valve_state_t state;
  ImVec2 location;
  char orientation; // H, V, L, or R
  ImVec2 label_location;
};

struct PID_ThrottleValve {
  const char *name;
  float (*angle)[FLIGHT_HISTORY_LENGTH * 2];
  ImVec2 location;
  char orientation; // H or V
  ImVec2 label_location;
  bool commanded_open; // Binary 2-click toggle command state
};

struct PID_QDLink {
  gse_valve_id gse_id; // Synced with gse_diagram.valves[gse_id]
  const char *name;
  ImVec2 location;
  char orientation; // H, V, L, or R
  ImVec2 label_location;
};

struct PID_Instrument {
  Instrument_Type::Instrument_Type instrument_type;
  const char *name;
  float (*reading)[FLIGHT_HISTORY_LENGTH * 2];
  ImVec2 location;
  ImVec2 attach_location;
  char attach_direction;
};

struct PID_Pipe {
  ImVec2 start;
  ImVec2 end;
  ImColor color;

  // color set to fade if one of these closed
  std::optional<valve_id> fill_valves[3];
  // color set to N2 if purge valves are open and fill valves closed
  std::optional<valve_id> purge_valves[3];

  ImVec2 control_point;
};

struct GSE_Pipe {
  ImVec2 start;
  ImVec2 end;
  ImColor color;

  // color set to fade if one of these GSE valves closed
  std::optional<gse_valve_id> fill_valves[3];
  // color set to N2_SVC (orange) if purge valves are open and fill valves closed
  std::optional<gse_valve_id> purge_valves[3];

  ImVec2 control_point;
};

struct PID_Diagram {
  PID_Valve valves[NUM_SV_BV_VALVES];
  PID_ThrottleValve throttle_valves[2];
  PID_QDLink qd_links[NUMBER_OF_VEHICLE_QDS];
  PID_Item pid_items[NUMBER_OF_PID_ITEMS];
  PID_Instrument instruments[NUMBER_OF_INSTRUMENTS];
  PID_Pipe pipes[NUMBER_OF_PIPES];
};

struct GSE_Diagram {
  PID_Valve valves[NUM_GSE_VALVES];
  PID_Item pid_items[NUMBER_OF_GSE_PID_ITEMS];
  PID_Instrument instruments[NUMBER_OF_GSE_INSTRUMENTS];
  GSE_Pipe pipes[NUMBER_OF_GSE_PIPES];
  float rg_n2_01_set_psi; // Tunable main N2 fill reg setpoint [psia]
};

extern PID_Diagram pid_diagram;
extern GSE_Diagram gse_diagram;

void init_diagram();
void init_gse_diagram();
