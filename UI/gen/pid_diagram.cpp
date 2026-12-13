#include "pid_diagram.h"
#include "ec_sensors.h"
#include "ec_valves.h"
#include "flight_history.h"

PID_Diagram pid_diagram;

void init_diagram() {
  pid_diagram.valves[SV_N2_01_rcs_pos_1] = {Valve_Type::Solenoid, "SV-N2-01", SV_N2_01_rcs_pos_1_default, ImVec2(250.0, -250.0), 'H', ImVec2(250.0, -280.0)};
  pid_diagram.valves[SV_N2_02_rcs_pos_2] = {Valve_Type::Solenoid, "SV-N2-02", SV_N2_02_rcs_pos_2_default, ImVec2(250.0, -200.0), 'H', ImVec2(250.0, -170.0)};
  pid_diagram.valves[SV_N2_03_rcs_neg_1] = {Valve_Type::Solenoid, "SV-N2-03", SV_N2_03_rcs_neg_1_default, ImVec2(350.0, -250.0), 'H', ImVec2(350.0, -280.0)};
  pid_diagram.valves[SV_N2_04_rcs_neg_2] = {Valve_Type::Solenoid, "SV-N2-04", SV_N2_04_rcs_neg_2_default, ImVec2(350.0, -200.0), 'H', ImVec2(350.0, -170.0)};
  pid_diagram.valves[SV_N2_05_ox_purge] = {Valve_Type::Solenoid, "SV-N2-05", SV_N2_05_ox_purge_default, ImVec2(0.0, 300.0), 'V', ImVec2(60.0, 300.0)};
  pid_diagram.valves[SV_N2_06_fu_purge] = {Valve_Type::Solenoid, "SV-N2-06", SV_N2_06_fu_purge_default, ImVec2(525.0, 300.0), 'V', ImVec2(465.0, 300.0)};
  pid_diagram.valves[SV_N2_07_igniter_purge] = {Valve_Type::Solenoid, "SV-N2-07", SV_N2_07_igniter_purge_default, ImVec2(300.0, 250.0), 'V', ImVec2(360.0, 250.0)};
  pid_diagram.valves[SV_O2_01_ox_igniter] = {Valve_Type::Solenoid, "SV-O2-01", SV_O2_01_ox_igniter_default, ImVec2(200.0, 375.0), 'H', ImVec2(200.0, 405.0)};
  pid_diagram.valves[SV_FU_01_fu_igniter] = {Valve_Type::Solenoid, "SV-FU-01", SV_FU_01_fu_igniter_default, ImVec2(400.0, 375.0), 'H', ImVec2(400.0, 405.0)};
  pid_diagram.valves[BV_N2_01_dump] = {Valve_Type::Ball, "BV-N2-01", BV_N2_01_dump_default, ImVec2(200.0, -75.0), 'H', ImVec2(200.0, -45.0)};
  pid_diagram.valves[BV_N2_02_fill] = {Valve_Type::Ball, "BV-N2-02", BV_N2_02_fill_default, ImVec2(550.0, -75.0), 'H', ImVec2(550.0, -45.0)};
  pid_diagram.valves[BV_O2_01_release] = {Valve_Type::Ball, "BV-O2-01", BV_O2_01_release_default, ImVec2(-250.0, -50.0), 'H', ImVec2(-250.0, -20.0)};
  pid_diagram.valves[BV_O2_02_drain] = {Valve_Type::Ball, "BV-O2-02", BV_O2_02_drain_default, ImVec2(-250.0, 200.0), 'H', ImVec2(-250.0, 230.0)};
  pid_diagram.valves[BV_O2_03_run] = {Valve_Type::Ball, "BV-O2-03", BV_O2_03_run_default, ImVec2(-150.0, 250.0), 'V', ImVec2(-90.0, 250.0)};
  pid_diagram.valves[BV_FU_01_release] = {Valve_Type::Ball, "BV-FU-01", BV_FU_01_release_default, ImVec2(850.0, -50.0), 'H', ImVec2(850.0, -20.0)};
  pid_diagram.valves[BV_FU_03_run] = {Valve_Type::Ball, "BV-FU-03", BV_FU_03_run_default, ImVec2(750.0, 250.0), 'V', ImVec2(690.0, 250.0)};
  pid_diagram.throttle_valves[0] = {"BV-O2-04", &FlightHistory.ec.fu_valve_angle, ImVec2(-75.0, 450.0), 'H', ImVec2(-75.0, 480.0)};
  pid_diagram.throttle_valves[1] = {"BV-FU-04", &FlightHistory.ec.fu_valve_angle, ImVec2(600.0, 700.0), 'H', ImVec2(600.0, 730.0)};

  pid_diagram.pid_items[0] = {PID_Type::Tank, "TK-O2-01", ImVec2(-150.0, 75.0), 'O'};
  pid_diagram.pid_items[1] = {PID_Type::Tank, "TK-FU-01", ImVec2(750.0, 75.0), 'F'};
  pid_diagram.pid_items[2] = {PID_Type::Tank, "TK-N2", ImVec2(300.0, 75.0), 'N'};
  pid_diagram.pid_items[3] = {PID_Type::Large_Nozzle, "Engine", ImVec2(300.0, 600.0), '.'};
  pid_diagram.pid_items[4] = {PID_Type::Igniter, "Igniter", ImVec2(330.0, 475.0), '.'};
  pid_diagram.pid_items[5] = {PID_Type::Small_Nozzle, "RCS-1", ImVec2(150.0, -250.0), 'L'};
  pid_diagram.pid_items[6] = {PID_Type::Small_Nozzle, "RCS-2", ImVec2(450.0, -250.0), 'R'};
  pid_diagram.pid_items[7] = {PID_Type::Small_Nozzle, "RCS-3", ImVec2(150.0, -200.0), 'L'};
  pid_diagram.pid_items[8] = {PID_Type::Small_Nozzle, "RCS-4", ImVec2(450.0, -200.0), 'R'};
  pid_diagram.pid_items[9] = {PID_Type::Reg, "RG-N2-03", ImVec2(400.0, -75.0), '.'};
  pid_diagram.pid_items[10] = {PID_Type::CheckValve, "CK-O2-01", ImVec2(-150.0, -90.0), 'V'};
  pid_diagram.pid_items[11] = {PID_Type::CheckValve, "CK-O2-02", ImVec2(0.0, 412.0), 'V'};
  pid_diagram.pid_items[12] = {PID_Type::CheckValve, "CK-O2-03", ImVec2(262.0, 325.0), 'V'};
  pid_diagram.pid_items[13] = {PID_Type::CheckValve, "CK-FU-01", ImVec2(750.0, -90.0), 'V'};
  pid_diagram.pid_items[14] = {PID_Type::CheckValve, "CK-FU-02", ImVec2(525.0, 650.0), 'V'};
  pid_diagram.pid_items[15] = {PID_Type::CheckValve, "CK-FU-03", ImVec2(338.0, 325.0), 'V'};
  pid_diagram.pid_items[16] = {PID_Type::ManualValve, "BV-FU-02", ImVec2(850.0, 200.0), 'H'};
  pid_diagram.pid_items[17] = {PID_Type::Tank, "TK-N2-BULK", ImVec2(1200.0, 75.0), 'N'};
  pid_diagram.pid_items[18] = {PID_Type::QD, "QD-O2-01", ImVec2(-320.0, 260.0), 'V'};
  pid_diagram.pid_items[19] = {PID_Type::QD, "QD-N2-01", ImVec2(440.0, 75.0), 'L'};
  pid_diagram.pid_items[20] = {PID_Type::QD, "QD-N2-01", ImVec2(980.0, 75.0), 'R'};
  static_assert(21 == NUMBER_OF_PID_ITEMS);

  pid_diagram.instruments[0] = {Instrument_Type::PT, "PT-FU-01", &FlightHistory.ec.pts.PT_FU_01_tank, ImVec2(890.0, 75.0), ImVec2(812.5, 75.0), 't'};
  pid_diagram.instruments[1] = {Instrument_Type::PT, "PT-N2-01", &FlightHistory.ec.pts.PT_N2_01_tank, ImVec2(440.0, 75.0), ImVec2(362.5, 75.0), 't'};
  pid_diagram.instruments[2] = {Instrument_Type::PT, "PT-N2-02", &FlightHistory.ec.pts.PT_N2_02_reg, ImVec2(500.0, -10.0), ImVec2(500.0, -75.0), 'u'};
  pid_diagram.instruments[3] = {Instrument_Type::PT, "PT-O2-01", &FlightHistory.ec.pts.PT_O2_01_tank, ImVec2(-10.0, 75.0), ImVec2(-87.5, 75.0), 't'};
  pid_diagram.instruments[4] = {Instrument_Type::TC, "TC-N2-01", &FlightHistory.ec.tcs.TC_N2_01_tank, ImVec2(180.0, 75.0), ImVec2(237.5, 75.0), 't'};
  pid_diagram.instruments[5] = {Instrument_Type::TC, "TC-O2-01", &FlightHistory.ec.tcs.TC_O2_01_tank, ImVec2(-270.0, 75.0), ImVec2(-212.5, 75.0), 't'};
  pid_diagram.instruments[6] = {Instrument_Type::PT, "PT-FU-02", &FlightHistory.ec.pts.PT_FU_02_inj, ImVec2(170.0, 590.0), ImVec2(250.0, 600.0), 't'};
  pid_diagram.instruments[7] = {Instrument_Type::PT, "PT-O2-02", &FlightHistory.ec.pts.PT_O2_02_inj, ImVec2(170.0, 510.0), ImVec2(250.0, 600.0), 'b'};
  pid_diagram.instruments[8] = {Instrument_Type::TC, "TC-FU-01", &FlightHistory.ec.tcs.TC_FU_01_inj, ImVec2(50.0, 590.0), ImVec2(250.0, 600.0), 't'};
  pid_diagram.instruments[9] = {Instrument_Type::TC, "TC-O2-02", &FlightHistory.ec.tcs.TC_O2_02_inj, ImVec2(50.0, 510.0), ImVec2(250.0, 600.0), 'b'};
  pid_diagram.instruments[10] = {Instrument_Type::PT, "PT-FU-04", &FlightHistory.ec.pts.PT_FU_04_igniter, ImVec2(420.0, 465.0), ImVec2(342.5, 465.0), 'l'};
  // TODO Pablo - wire up this sensor
  pid_diagram.instruments[11] = {Instrument_Type::PT, "PT-N2-BULK", &FlightHistory.ec.pts.PT_FU_04_igniter, ImVec2(1340.0, 75.0), ImVec2(1262.5, 75.0), 't'};
  static_assert(12 == NUMBER_OF_INSTRUMENTS);

  pid_diagram.pipes[0] = {ImVec2(625.0, -125.0), ImVec2(625.0, 200.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[1] = {ImVec2(0.0, 270.0), ImVec2(625.0, 200.0), PID_COLOR_N2, {BV_N2_02_fill}, {}, ImVec2(0.0, 200.0)};
  pid_diagram.pipes[2] = {ImVec2(525.0, 270.0), ImVec2(525.0, 200.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[3] = {ImVec2(300.0, 220.0), ImVec2(300.0, 200.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[4] = {ImVec2(0.0, 330.0), ImVec2(0.0, 397.0), PID_COLOR_N2, {SV_N2_05_ox_purge, BV_N2_02_fill}, {}};
  pid_diagram.pipes[5] = {ImVec2(0.0, 427.0), ImVec2(125.0, 450.0), PID_COLOR_O2, {BV_O2_03_run}, {SV_N2_05_ox_purge, BV_N2_02_fill}, ImVec2(0.0, 450.0)};
  pid_diagram.pipes[6] = {ImVec2(525.0, 330.0), ImVec2(525.0, 635.0), PID_COLOR_N2, {SV_N2_06_fu_purge, BV_N2_02_fill}, {}};
  pid_diagram.pipes[7] = {ImVec2(525.0, 665.0), ImVec2(525.0, 700.0), PID_COLOR_FU, {BV_FU_03_run}, {SV_N2_06_fu_purge, BV_N2_02_fill}};
  pid_diagram.pipes[8] = {ImVec2(300.0, 280.0), ImVec2(262.0, 300.0), PID_COLOR_N2, {SV_N2_07_igniter_purge, BV_N2_02_fill}, {}, ImVec2(300.0, 300.0)};
  pid_diagram.pipes[9] = {ImVec2(300.0, 280.0), ImVec2(338.0, 300.0), PID_COLOR_N2, {SV_N2_07_igniter_purge, BV_N2_02_fill}, {}, ImVec2(300.0, 300.0)};
  pid_diagram.pipes[10] = {ImVec2(262.0, 310.0), ImVec2(262.0, 300.0), PID_COLOR_N2, {SV_N2_07_igniter_purge, BV_N2_02_fill}, {}};
  pid_diagram.pipes[11] = {ImVec2(262.0, 340.0), ImVec2(262.0, 375.0), PID_COLOR_O2, {BV_O2_03_run, SV_O2_01_ox_igniter}, {SV_N2_07_igniter_purge, BV_N2_02_fill}};
  pid_diagram.pipes[12] = {ImVec2(338.0, 310.0), ImVec2(338.0, 300.0), PID_COLOR_N2, {SV_N2_07_igniter_purge, BV_N2_02_fill}, {}};
  pid_diagram.pipes[13] = {ImVec2(338.0, 340.0), ImVec2(338.0, 375.0), PID_COLOR_FU, {BV_FU_03_run, SV_FU_01_fu_igniter}, {SV_N2_07_igniter_purge, BV_N2_02_fill}};
  pid_diagram.pipes[14] = {ImVec2(-150.0, 180.0), ImVec2(-150.0, 220.0), PID_COLOR_O2, {}, {}};
  pid_diagram.pipes[15] = {ImVec2(750.0, 180.0), ImVec2(750.0, 220.0), PID_COLOR_FU, {}, {}};
  pid_diagram.pipes[16] = {ImVec2(-150.0, 280.0), ImVec2(-105.0, 450.0), PID_COLOR_O2, {BV_O2_03_run}, {}, ImVec2(-150.0, 450.0)};
  pid_diagram.pipes[17] = {ImVec2(750.0, 280.0), ImVec2(630.0, 700.0), PID_COLOR_FU, {BV_FU_03_run}, {}, ImVec2(750.0, 700.0)};
  pid_diagram.pipes[18] = {ImVec2(-45.0, 450.0), ImVec2(300.0, 500.0), PID_COLOR_O2, {BV_O2_03_run}, {SV_N2_05_ox_purge, BV_N2_02_fill}, ImVec2(300.0, 450.0)};
  pid_diagram.pipes[19] = {ImVec2(570.0, 700.0), ImVec2(340.0, 700.0), PID_COLOR_FU, {BV_FU_03_run}, {SV_N2_06_fu_purge, BV_N2_02_fill}};
  pid_diagram.pipes[20] = {ImVec2(-150.0, 375.0), ImVec2(170.0, 375.0), PID_COLOR_O2, {BV_O2_03_run}, {}};
  pid_diagram.pipes[21] = {ImVec2(750.0, 375.0), ImVec2(430.0, 375.0), PID_COLOR_FU, {BV_FU_03_run}, {}};
  pid_diagram.pipes[22] = {ImVec2(230.0, 375.0), ImVec2(321.6666666666667, 450.0), PID_COLOR_O2, {BV_O2_03_run, SV_O2_01_ox_igniter}, {SV_N2_07_igniter_purge, BV_N2_02_fill}, ImVec2(321.6666666666667, 375.0)};
  pid_diagram.pipes[23] = {ImVec2(370.0, 375.0), ImVec2(338.3333333333333, 450.0), PID_COLOR_FU, {BV_FU_03_run, SV_FU_01_fu_igniter}, {SV_N2_07_igniter_purge, BV_N2_02_fill}, ImVec2(338.3333333333333, 375.0)};
  pid_diagram.pipes[24] = {ImVec2(230.0, -75.0), ImVec2(300.0, -30.0), PID_COLOR_N2, {}, {}, ImVec2(300.0, -75.0)};
  pid_diagram.pipes[25] = {ImVec2(380.0, -75.0), ImVec2(300.0, -30.0), PID_COLOR_N2, {}, {}, ImVec2(300.0, -75.0)};
  pid_diagram.pipes[26] = {ImVec2(-150.0, -30.0), ImVec2(-150.0, -75.0), PID_COLOR_O2, {}, {}};
  pid_diagram.pipes[27] = {ImVec2(-150.0, -105.0), ImVec2(-150.0, -125.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[28] = {ImVec2(750.0, -30.0), ImVec2(750.0, -75.0), PID_COLOR_FU, {}, {}};
  pid_diagram.pipes[29] = {ImVec2(750.0, -105.0), ImVec2(750.0, -125.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[30] = {ImVec2(-150.0, -125.0), ImVec2(750.0, -125.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[31] = {ImVec2(520.0, -75.0), ImVec2(420.0, -75.0), PID_COLOR_N2, {}, {}};
  pid_diagram.pipes[32] = {ImVec2(580.0, -75.0), ImVec2(625.0, 0.0), PID_COLOR_N2, {BV_N2_02_fill}, {}, ImVec2(625.0, -75.0)};
  pid_diagram.pipes[33] = {ImVec2(220.0, -250.0), ImVec2(175.0, -250.0), PID_COLOR_N2, {SV_N2_01_rcs_pos_1, BV_N2_02_fill}, {}};
  pid_diagram.pipes[34] = {ImVec2(220.0, -200.0), ImVec2(175.0, -200.0), PID_COLOR_N2, {SV_N2_02_rcs_pos_2, BV_N2_02_fill}, {}};
  pid_diagram.pipes[35] = {ImVec2(380.0, -250.0), ImVec2(425.0, -250.0), PID_COLOR_N2, {SV_N2_03_rcs_neg_1, BV_N2_02_fill}, {}};
  pid_diagram.pipes[36] = {ImVec2(380.0, -200.0), ImVec2(425.0, -200.0), PID_COLOR_N2, {SV_N2_04_rcs_neg_2, BV_N2_02_fill}, {}};
  pid_diagram.pipes[37] = {ImVec2(280.0, -250.0), ImVec2(320.0, -250.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[38] = {ImVec2(280.0, -200.0), ImVec2(320.0, -200.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[39] = {ImVec2(300.0, -250.0), ImVec2(300.0, -125.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  pid_diagram.pipes[40] = {ImVec2(-220.0, 200.0), ImVec2(-150.0, 200.0), PID_COLOR_O2, {}, {}};
  pid_diagram.pipes[41] = {ImVec2(-220.0, -50.0), ImVec2(-150.0, -30.0), PID_COLOR_O2, {}, {}, ImVec2(-150.0, -50.0)};
  pid_diagram.pipes[42] = {ImVec2(830.0, 200.0), ImVec2(750.0, 200.0), PID_COLOR_FU, {}, {}};
  pid_diagram.pipes[43] = {ImVec2(820.0, -50.0), ImVec2(750.0, -30.0), PID_COLOR_FU, {}, {}, ImVec2(750.0, -50.0)};

  // TODO Pablo - review this, particulary the valve dependencies
  pid_diagram.pipes[44] = {ImVec2(-280.0, 200.0), ImVec2(-320.0, 244.0), PID_COLOR_O2, {BV_O2_02_drain}, {}, ImVec2(-320.0, 200.0)};
  pid_diagram.pipes[45] = {ImVec2(-320.0, 276.0), ImVec2(-320.0, 320.0), PID_COLOR_O2, {BV_O2_02_drain}, {}};
  pid_diagram.pipes[46] = {ImVec2(362.5, 75.0), ImVec2(426.0, 75.0), PID_COLOR_N2, {}, {}};
  pid_diagram.pipes[47] = {ImVec2(1137.5, 75.0), ImVec2(1085.0, 75.0), PID_COLOR_N2, {}, {}};
  pid_diagram.pipes[48] = {ImVec2(1055.0, 75.0), ImVec2(994.0, 75.0), PID_COLOR_N2, {BV_N2_02_fill}, {}};
  static_assert(49 == NUMBER_OF_PIPES);
}