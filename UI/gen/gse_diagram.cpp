#include "pid_diagram.h"
#include "ec_sensors.h"
#include "ec_valves.h"
#include "gse_sensors.h"
#include "gse_valves.h"
#include "flight_history.h"

GSE_Diagram gse_diagram;

void init_gse_diagram() {
  gse_diagram.valves[GSE_BV_N2_01] = {Valve_Type::Ball, "BV-N2-01", GSE_BV_N2_01_default, ImVec2(430.0, -140.0), 'H', ImVec2(430.0, -110.0)};
  gse_diagram.valves[GSE_BV_N2_02] = {Valve_Type::Ball, "BV-N2-02", GSE_BV_N2_02_default, ImVec2(580.0, -235.0), 'V', ImVec2(640.0, -235.0)};
  gse_diagram.valves[GSE_SV_N2_01] = {Valve_Type::Solenoid, "SV-N2-01", GSE_SV_N2_01_default, ImVec2(50.0, 15.0), 'V', ImVec2(110.0, 15.0)};
  gse_diagram.valves[GSE_SV_N2_02] = {Valve_Type::Solenoid, "SV-N2-02", GSE_SV_N2_02_default, ImVec2(560.0, 140.0), 'H', ImVec2(560.0, 170.0)};
  gse_diagram.valves[GSE_MV_N2_01] = {Valve_Type::Manual, "MV-N2-01", GSE_MV_N2_01_default, ImVec2(360.0, 250.0), 'V', ImVec2(420.0, 250.0)};
  gse_diagram.valves[GSE_BV_O2_01] = {Valve_Type::Ball, "BV-O2-01", GSE_BV_O2_01_default, ImVec2(200.0, 420.0), 'H', ImVec2(200.0, 450.0)};
  gse_diagram.valves[GSE_BV_O2_02] = {Valve_Type::Ball, "BV-O2-02", GSE_BV_O2_02_default, ImVec2(540.0, 325.0), 'V', ImVec2(600.0, 325.0)};

  gse_diagram.pid_items[0] = {PID_Type::Tank, "Fill 12-Pack", ImVec2(-220.0, -140.0), 'N'};
  gse_diagram.pid_items[1] = {PID_Type::BoostPump, "N2 Boost Pump", ImVec2(50.0, -140.0), 'H'};
  gse_diagram.pid_items[2] = {PID_Type::Reg, "RG-N2-02", ImVec2(185.0, -140.0), '.'};
  gse_diagram.pid_items[3] = {PID_Type::Tank, "Service N2", ImVec2(-220.0, 140.0), 'S'};
  gse_diagram.pid_items[4] = {PID_Type::Reg, "RG-N2-01", ImVec2(-40.0, 140.0), '.'};
  gse_diagram.pid_items[5] = {PID_Type::Manifold, "SERVICE MANIFOLD", ImVec2(360.0, 140.0), '.'};
  gse_diagram.pid_items[6] = {PID_Type::Manifold, "QD PISTON", ImVec2(740.0, 140.0), '.'};
  gse_diagram.pid_items[7] = {PID_Type::CheckValve, "CK-N2-01", ImVec2(360.0, 345.0), 'V'};
  gse_diagram.pid_items[8] = {PID_Type::Tank, "LOX Dewar", ImVec2(-220.0, 420.0), 'O'};
  gse_diagram.pid_items[9] = {PID_Type::QD, "QD-N2-01", ImVec2(760.0, -140.0), 'H'};
  gse_diagram.pid_items[10] = {PID_Type::QD, "QD-O2-01", ImVec2(760.0, 420.0), 'H'};
  static_assert(11 == NUMBER_OF_GSE_PID_ITEMS);

  gse_diagram.instruments[0] = {Instrument_Type::PT, "PT-N2-01", &FlightHistory.gse.pts.GSE_PT_N2_01, ImVec2(-65.0, -205.0), ImVec2(-65.0, -140.0), 'd'};
  gse_diagram.instruments[1] = {Instrument_Type::PT, "PT-N2-02", &FlightHistory.gse.pts.GSE_PT_N2_02, ImVec2(315.0, -205.0), ImVec2(315.0, -140.0), 'd'};
  gse_diagram.instruments[2] = {Instrument_Type::PT, "PT-N2-03", &FlightHistory.gse.pts.GSE_PT_N2_03, ImVec2(376.0, 45.0), ImVec2(360.0, 105.0), 'd'};
  gse_diagram.instruments[3] = {Instrument_Type::PT, "PT-O2-01", &FlightHistory.gse.pts.GSE_PT_O2_01, ImVec2(-35.0, 350.0), ImVec2(-35.0, 420.0), 'd'};
  gse_diagram.instruments[4] = {Instrument_Type::TC, "TC-O2-01", &FlightHistory.gse.tcs.GSE_TC_O2_01, ImVec2(85.0, 350.0), ImVec2(85.0, 420.0), 'd'};
  gse_diagram.instruments[5] = {Instrument_Type::PT, "PT-DEWAR", &FlightHistory.gse.pts.GSE_PT_O2_Dewar, ImVec2(-204.0, 290.0), ImVec2(-220.0, 315.0), 'd'};
  static_assert(6 == NUMBER_OF_GSE_INSTRUMENTS);

  gse_diagram.pipes[0] = {ImVec2(-157.5, -140.0), ImVec2(24.0, -140.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[1] = {ImVec2(76.0, -140.0), ImVec2(165.0, -140.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[2] = {ImVec2(205.0, -140.0), ImVec2(400.0, -140.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[3] = {ImVec2(460.0, -140.0), ImVec2(742.0, -140.0), PID_COLOR_N2, {GSE_BV_N2_01}, {}};
  gse_diagram.pipes[4] = {ImVec2(580.0, -140.0), ImVec2(580.0, -205.0), PID_COLOR_N2, {GSE_BV_N2_01}, {}};
  gse_diagram.pipes[5] = {ImVec2(580.0, -265.0), ImVec2(580.0, -295.0), PID_COLOR_N2, {GSE_BV_N2_01, GSE_BV_N2_02}, {}};
  gse_diagram.pipes[6] = {ImVec2(-157.5, 140.0), ImVec2(-60.0, 140.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[7] = {ImVec2(-20.0, 140.0), ImVec2(280.0, 140.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[8] = {ImVec2(50.0, 140.0), ImVec2(50.0, 45.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[9] = {ImVec2(50.0, -15.0), ImVec2(50.0, -114.0), PID_COLOR_N2_SVC, {GSE_SV_N2_01}, {}};
  gse_diagram.pipes[10] = {ImVec2(440.0, 140.0), ImVec2(530.0, 140.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[11] = {ImVec2(590.0, 140.0), ImVec2(660.0, 140.0), PID_COLOR_N2_SVC, {GSE_SV_N2_02}, {}};
  gse_diagram.pipes[12] = {ImVec2(360.0, 175.0), ImVec2(360.0, 220.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[13] = {ImVec2(360.0, 280.0), ImVec2(360.0, 330.0), PID_COLOR_N2_SVC, {GSE_MV_N2_01}, {}};
  gse_diagram.pipes[14] = {ImVec2(360.0, 360.0), ImVec2(360.0, 420.0), PID_COLOR_N2_SVC, {GSE_MV_N2_01}, {}};
  gse_diagram.pipes[15] = {ImVec2(-157.5, 420.0), ImVec2(170.0, 420.0), PID_COLOR_O2, {}, {}};
  gse_diagram.pipes[16] = {ImVec2(230.0, 420.0), ImVec2(742.0, 420.0), PID_COLOR_O2, {GSE_BV_O2_01}, {GSE_MV_N2_01}};
  gse_diagram.pipes[17] = {ImVec2(540.0, 420.0), ImVec2(540.0, 355.0), PID_COLOR_O2, {GSE_BV_O2_01}, {GSE_MV_N2_01}};
  gse_diagram.pipes[18] = {ImVec2(540.0, 295.0), ImVec2(540.0, 265.0), PID_COLOR_O2, {GSE_BV_O2_01, GSE_BV_O2_02}, {GSE_MV_N2_01, GSE_BV_O2_02}};
  static_assert(19 == NUMBER_OF_GSE_PIPES);
}