#include "pid_diagram.h"
#include "ec_sensors.h"
#include "ec_valves.h"
#include "gse_sensors.h"
#include "gse_valves.h"
#include "flight_history.h"

GSE_Diagram gse_diagram;

void init_gse_diagram() {
  gse_diagram.rg_n2_01_set_psi = 4500.0f;
  gse_diagram.valves[GSE_NV_N2_01] = {Valve_Type::Needle, "NV-N2-01", GSE_NV_N2_01_default, ImVec2(240.0, -170.0), 'V', ImVec2(300.0, -170.0)};
  gse_diagram.valves[GSE_BV_N2_01] = {Valve_Type::Ball, "BV-N2-01", GSE_BV_N2_01_default, ImVec2(470.0, -75.0), 'H', ImVec2(470.0, -45.0)};
  gse_diagram.valves[GSE_BV_N2_02] = {Valve_Type::Ball, "BV-N2-02", GSE_BV_N2_02_default, ImVec2(620.0, -170.0), 'V', ImVec2(680.0, -170.0)};
  gse_diagram.valves[QD_N2_01] = {Valve_Type::QD, "QD-N2-01", QD_N2_01_default, ImVec2(790.0, -75.0), 'H', ImVec2(790.0, -45.0)};
  gse_diagram.valves[GSE_MV_N2_01] = {Valve_Type::Manual, "MV-N2-01", GSE_MV_N2_01_default, ImVec2(310.0, 265.0), 'H', ImVec2(310.0, 295.0)};
  gse_diagram.valves[GSE_BV_O2_01] = {Valve_Type::Ball, "BV-O2-01", GSE_BV_O2_01_default, ImVec2(160.0, 420.0), 'H', ImVec2(160.0, 450.0)};
  gse_diagram.valves[GSE_BV_O2_02] = {Valve_Type::Ball, "BV-O2-02", GSE_BV_O2_02_default, ImVec2(540.0, 325.0), 'V', ImVec2(600.0, 325.0)};
  gse_diagram.valves[QD_O2_01] = {Valve_Type::QD, "QD-O2-01", QD_O2_01_default, ImVec2(790.0, 420.0), 'H', ImVec2(790.0, 450.0)};

  gse_diagram.pid_items[0] = {PID_Type::Tank, "K-Bottles", ImVec2(-220.0, -75.0), 'N'};
  gse_diagram.pid_items[1] = {PID_Type::Reg, "RG-N2-01", ImVec2(80.0, -75.0), '.'};
  gse_diagram.pid_items[2] = {PID_Type::Reg, "RG-N2-02", ImVec2(160.0, 150.0), '.'};
  gse_diagram.pid_items[3] = {PID_Type::Manifold, "SERVICE MANIFOLD", ImVec2(410.0, 150.0), '.'};
  gse_diagram.pid_items[4] = {PID_Type::CheckValve, "CK-N2-01", ImVec2(260.0, 355.0), 'V'};
  gse_diagram.pid_items[5] = {PID_Type::Tank, "LOX Dewar", ImVec2(-220.0, 420.0), 'O'};
  static_assert(6 == NUMBER_OF_GSE_PID_ITEMS);

  gse_diagram.instruments[0] = {Instrument_Type::PT, "PG-N2-01", &FlightHistory.gse.pts.GSE_PT_N2_KBottles, ImVec2(-220.0, -215.0), ImVec2(-220.0, -180.0), 'b'};
  gse_diagram.instruments[1] = {Instrument_Type::PT, "PT-N2-01", &FlightHistory.gse.pts.GSE_PT_N2_01, ImVec2(360.0, -150.0), ImVec2(360.0, -75.0), 'b'};
  gse_diagram.instruments[2] = {Instrument_Type::PT, "PG-N2-03", &FlightHistory.gse.pts.GSE_PT_N2_Service, ImVec2(410.0, 55.0), ImVec2(410.0, 120.0), 'b'};
  gse_diagram.instruments[3] = {Instrument_Type::PT, "PT-O2-01", &FlightHistory.gse.pts.GSE_PT_O2_01, ImVec2(0.0, 345.0), ImVec2(0.0, 420.0), 'b'};
  gse_diagram.instruments[4] = {Instrument_Type::PT, "PT-DEWAR", &FlightHistory.gse.pts.GSE_PT_O2_Dewar, ImVec2(-220.0, 280.0), ImVec2(-220.0, 315.0), 'b'};
  static_assert(5 == NUMBER_OF_GSE_INSTRUMENTS);

  gse_diagram.pipes[0] = {ImVec2(-157.5, -75.0), ImVec2(60.0, -75.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[1] = {ImVec2(100.0, -75.0), ImVec2(440.0, -75.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[2] = {ImVec2(240.0, -75.0), ImVec2(240.0, -140.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[3] = {ImVec2(240.0, -200.0), ImVec2(240.0, -230.0), PID_COLOR_N2, {GSE_NV_N2_01}, {}};
  gse_diagram.pipes[4] = {ImVec2(500.0, -75.0), ImVec2(772.0, -75.0), PID_COLOR_N2, {GSE_BV_N2_01}, {}};
  gse_diagram.pipes[5] = {ImVec2(620.0, -75.0), ImVec2(620.0, -140.0), PID_COLOR_N2, {GSE_BV_N2_01}, {}};
  gse_diagram.pipes[6] = {ImVec2(620.0, -200.0), ImVec2(620.0, -230.0), PID_COLOR_N2, {GSE_BV_N2_01, GSE_BV_N2_02}, {}};
  gse_diagram.pipes[7] = {ImVec2(-40.0, -75.0), ImVec2(-40.0, 150.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[8] = {ImVec2(-40.0, 150.0), ImVec2(140.0, 150.0), PID_COLOR_N2, {}, {}};
  gse_diagram.pipes[9] = {ImVec2(180.0, 150.0), ImVec2(345.0, 150.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[10] = {ImVec2(410.0, 180.0), ImVec2(410.0, 265.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[11] = {ImVec2(410.0, 265.0), ImVec2(340.0, 265.0), PID_COLOR_N2_SVC, {}, {}};
  gse_diagram.pipes[12] = {ImVec2(280.0, 265.0), ImVec2(260.0, 340.0), PID_COLOR_N2_SVC, {GSE_MV_N2_01}, {}, ImVec2(260.0, 265.0)};
  gse_diagram.pipes[13] = {ImVec2(260.0, 370.0), ImVec2(260.0, 420.0), PID_COLOR_N2_SVC, {GSE_MV_N2_01}, {}};
  gse_diagram.pipes[14] = {ImVec2(-157.5, 420.0), ImVec2(130.0, 420.0), PID_COLOR_O2, {}, {}};
  gse_diagram.pipes[15] = {ImVec2(190.0, 420.0), ImVec2(772.0, 420.0), PID_COLOR_O2, {GSE_BV_O2_01}, {GSE_MV_N2_01}};
  gse_diagram.pipes[16] = {ImVec2(540.0, 420.0), ImVec2(540.0, 355.0), PID_COLOR_O2, {GSE_BV_O2_01}, {GSE_MV_N2_01}};
  static_assert(17 == NUMBER_OF_GSE_PIPES);
}
