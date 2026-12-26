#include "flight_history.h"

flight_history_t FlightHistory;

int read_start_pos; // points to the oldest stored data
int read_end_pos; // points to the most recently written data, always equal to read_start + FLIGHT_HISTORY_LENGTH - 1
int write_pos; // points to the next location to write (same as read_start)

void init_fh() {
  write_pos = 0;
  read_start_pos = write_pos;
  read_end_pos = read_start_pos + FLIGHT_HISTORY_LENGTH - 1;
}

void commit_packet(gnc_telemetry_t packet) {
  FlightHistory.gnc.accel.x[write_pos] = packet.accel.x;
  FlightHistory.gnc.accel.x[write_pos + FLIGHT_HISTORY_LENGTH] = packet.accel.x;
  FlightHistory.gnc.accel.y[write_pos] = packet.accel.y;
  FlightHistory.gnc.accel.y[write_pos + FLIGHT_HISTORY_LENGTH] = packet.accel.y;
  FlightHistory.gnc.accel.z[write_pos] = packet.accel.z;
  FlightHistory.gnc.accel.z[write_pos + FLIGHT_HISTORY_LENGTH] = packet.accel.z;
  FlightHistory.gnc.gyro_yaw[write_pos] = packet.gyro_yaw;
  FlightHistory.gnc.gyro_yaw[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gyro_yaw;
  FlightHistory.gnc.gyro_pitch[write_pos] = packet.gyro_pitch;
  FlightHistory.gnc.gyro_pitch[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gyro_pitch;
  FlightHistory.gnc.gyro_roll[write_pos] = packet.gyro_roll;
  FlightHistory.gnc.gyro_roll[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gyro_roll;
  FlightHistory.gnc.mag.x[write_pos] = packet.mag.x;
  FlightHistory.gnc.mag.x[write_pos + FLIGHT_HISTORY_LENGTH] = packet.mag.x;
  FlightHistory.gnc.mag.y[write_pos] = packet.mag.y;
  FlightHistory.gnc.mag.y[write_pos + FLIGHT_HISTORY_LENGTH] = packet.mag.y;
  FlightHistory.gnc.mag.z[write_pos] = packet.mag.z;
  FlightHistory.gnc.mag.z[write_pos + FLIGHT_HISTORY_LENGTH] = packet.mag.z;
  FlightHistory.gnc.gps_pos.north[write_pos] = packet.gps_pos.north;
  FlightHistory.gnc.gps_pos.north[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_pos.north;
  FlightHistory.gnc.gps_pos.west[write_pos] = packet.gps_pos.west;
  FlightHistory.gnc.gps_pos.west[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_pos.west;
  FlightHistory.gnc.gps_pos.up[write_pos] = packet.gps_pos.up;
  FlightHistory.gnc.gps_pos.up[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_pos.up;
  FlightHistory.gnc.gps_vel.north[write_pos] = packet.gps_vel.north;
  FlightHistory.gnc.gps_vel.north[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_vel.north;
  FlightHistory.gnc.gps_vel.west[write_pos] = packet.gps_vel.west;
  FlightHistory.gnc.gps_vel.west[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_vel.west;
  FlightHistory.gnc.gps_vel.up[write_pos] = packet.gps_vel.up;
  FlightHistory.gnc.gps_vel.up[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_vel.up;
  FlightHistory.gnc.state_q_vec_new[write_pos] = packet.state_q_vec_new;
  FlightHistory.gnc.state_q_vec_new[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_q_vec_new;
  FlightHistory.gnc.state_q_vec_0[write_pos] = packet.state_q_vec_0;
  FlightHistory.gnc.state_q_vec_0[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_q_vec_0;
  FlightHistory.gnc.state_q_vec_1[write_pos] = packet.state_q_vec_1;
  FlightHistory.gnc.state_q_vec_1[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_q_vec_1;
  FlightHistory.gnc.state_q_vec_2[write_pos] = packet.state_q_vec_2;
  FlightHistory.gnc.state_q_vec_2[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_q_vec_2;
  FlightHistory.gnc.state_pos_north[write_pos] = packet.state_pos_north;
  FlightHistory.gnc.state_pos_north[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_pos_north;
  FlightHistory.gnc.state_pos_west[write_pos] = packet.state_pos_west;
  FlightHistory.gnc.state_pos_west[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_pos_west;
  FlightHistory.gnc.state_pos_up[write_pos] = packet.state_pos_up;
  FlightHistory.gnc.state_pos_up[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_pos_up;
  FlightHistory.gnc.state_vel_north[write_pos] = packet.state_vel_north;
  FlightHistory.gnc.state_vel_north[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_vel_north;
  FlightHistory.gnc.state_vel_west[write_pos] = packet.state_vel_west;
  FlightHistory.gnc.state_vel_west[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_vel_west;
  FlightHistory.gnc.state_vel_up[write_pos] = packet.state_vel_up;
  FlightHistory.gnc.state_vel_up[write_pos + FLIGHT_HISTORY_LENGTH] = packet.state_vel_up;
  FlightHistory.gnc.gyro_bias_yaw[write_pos] = packet.gyro_bias_yaw;
  FlightHistory.gnc.gyro_bias_yaw[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gyro_bias_yaw;
  FlightHistory.gnc.gyro_bias_pitch[write_pos] = packet.gyro_bias_pitch;
  FlightHistory.gnc.gyro_bias_pitch[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gyro_bias_pitch;
  FlightHistory.gnc.gyro_bias_roll[write_pos] = packet.gyro_bias_roll;
  FlightHistory.gnc.gyro_bias_roll[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gyro_bias_roll;
  FlightHistory.gnc.accel_bias_x[write_pos] = packet.accel_bias_x;
  FlightHistory.gnc.accel_bias_x[write_pos + FLIGHT_HISTORY_LENGTH] = packet.accel_bias_x;
  FlightHistory.gnc.accel_bias_y[write_pos] = packet.accel_bias_y;
  FlightHistory.gnc.accel_bias_y[write_pos + FLIGHT_HISTORY_LENGTH] = packet.accel_bias_y;
  FlightHistory.gnc.accel_bias_z[write_pos] = packet.accel_bias_z;
  FlightHistory.gnc.accel_bias_z[write_pos + FLIGHT_HISTORY_LENGTH] = packet.accel_bias_z;
  FlightHistory.gnc.mag_bias_x[write_pos] = packet.mag_bias_x;
  FlightHistory.gnc.mag_bias_x[write_pos + FLIGHT_HISTORY_LENGTH] = packet.mag_bias_x;
  FlightHistory.gnc.mag_bias_y[write_pos] = packet.mag_bias_y;
  FlightHistory.gnc.mag_bias_y[write_pos + FLIGHT_HISTORY_LENGTH] = packet.mag_bias_y;
  FlightHistory.gnc.mag_bias_z[write_pos] = packet.mag_bias_z;
  FlightHistory.gnc.mag_bias_z[write_pos + FLIGHT_HISTORY_LENGTH] = packet.mag_bias_z;
  FlightHistory.gnc.gimbal_yaw_raw[write_pos] = packet.gimbal_yaw_raw;
  FlightHistory.gnc.gimbal_yaw_raw[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gimbal_yaw_raw;
  FlightHistory.gnc.gimbal_pitch_raw[write_pos] = packet.gimbal_pitch_raw;
  FlightHistory.gnc.gimbal_pitch_raw[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gimbal_pitch_raw;
  FlightHistory.gnc.thrust_N[write_pos] = packet.thrust_N;
  FlightHistory.gnc.thrust_N[write_pos + FLIGHT_HISTORY_LENGTH] = packet.thrust_N;
  FlightHistory.gnc.roll_rad_sec_squared[write_pos] = packet.roll_rad_sec_squared;
  FlightHistory.gnc.roll_rad_sec_squared[write_pos + FLIGHT_HISTORY_LENGTH] = packet.roll_rad_sec_squared;
  FlightHistory.gnc.target_pos.north[write_pos] = packet.target_pos.north;
  FlightHistory.gnc.target_pos.north[write_pos + FLIGHT_HISTORY_LENGTH] = packet.target_pos.north;
  FlightHistory.gnc.target_pos.west[write_pos] = packet.target_pos.west;
  FlightHistory.gnc.target_pos.west[write_pos + FLIGHT_HISTORY_LENGTH] = packet.target_pos.west;
  FlightHistory.gnc.target_pos.up[write_pos] = packet.target_pos.up;
  FlightHistory.gnc.target_pos.up[write_pos + FLIGHT_HISTORY_LENGTH] = packet.target_pos.up;
  FlightHistory.gnc.elapsed_time[write_pos] = packet.elapsed_time;
  FlightHistory.gnc.elapsed_time[write_pos + FLIGHT_HISTORY_LENGTH] = packet.elapsed_time;
  FlightHistory.gnc.GND_flag[write_pos] = packet.GND_flag;
  FlightHistory.gnc.GND_flag[write_pos + FLIGHT_HISTORY_LENGTH] = packet.GND_flag;
  FlightHistory.gnc.flight_armed[write_pos] = packet.flight_armed;
  FlightHistory.gnc.flight_armed[write_pos + FLIGHT_HISTORY_LENGTH] = packet.flight_armed;
  FlightHistory.gnc.thrust_perc[write_pos] = packet.thrust_perc;
  FlightHistory.gnc.thrust_perc[write_pos + FLIGHT_HISTORY_LENGTH] = packet.thrust_perc;
  FlightHistory.gnc.rtk_status[write_pos] = packet.rtk_status;
  FlightHistory.gnc.rtk_status[write_pos + FLIGHT_HISTORY_LENGTH] = packet.rtk_status;
  FlightHistory.gnc.gps_hor_prec[write_pos] = packet.gps_hor_prec;
  FlightHistory.gnc.gps_hor_prec[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_hor_prec;
  FlightHistory.gnc.gps_ver_prec[write_pos] = packet.gps_ver_prec;
  FlightHistory.gnc.gps_ver_prec[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_ver_prec;
  FlightHistory.gnc.gps_sat_count[write_pos] = packet.gps_sat_count;
  FlightHistory.gnc.gps_sat_count[write_pos + FLIGHT_HISTORY_LENGTH] = packet.gps_sat_count;
};

void commit_packet(ec_telemetry_t packet) {
  FlightHistory.ec.pts.crc_errors[write_pos] = packet.pts.crc_errors;
  FlightHistory.ec.pts.crc_errors[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.crc_errors;
  FlightHistory.ec.pts.PT_1[write_pos] = packet.pts.PT_1;
  FlightHistory.ec.pts.PT_1[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_1;
  FlightHistory.ec.pts.PT_2[write_pos] = packet.pts.PT_2;
  FlightHistory.ec.pts.PT_2[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_2;
  FlightHistory.ec.pts.PT_3[write_pos] = packet.pts.PT_3;
  FlightHistory.ec.pts.PT_3[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_3;
  FlightHistory.ec.pts.PT_4[write_pos] = packet.pts.PT_4;
  FlightHistory.ec.pts.PT_4[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_4;
  FlightHistory.ec.pts.PT_5[write_pos] = packet.pts.PT_5;
  FlightHistory.ec.pts.PT_5[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_5;
  FlightHistory.ec.pts.PT_6[write_pos] = packet.pts.PT_6;
  FlightHistory.ec.pts.PT_6[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_6;
  FlightHistory.ec.pts.PT_7[write_pos] = packet.pts.PT_7;
  FlightHistory.ec.pts.PT_7[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_7;
  FlightHistory.ec.pts.PT_8[write_pos] = packet.pts.PT_8;
  FlightHistory.ec.pts.PT_8[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_8;
  FlightHistory.ec.pts.PT_9[write_pos] = packet.pts.PT_9;
  FlightHistory.ec.pts.PT_9[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_9;
  FlightHistory.ec.pts.PT_10[write_pos] = packet.pts.PT_10;
  FlightHistory.ec.pts.PT_10[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_10;
  FlightHistory.ec.pts.PT_11[write_pos] = packet.pts.PT_11;
  FlightHistory.ec.pts.PT_11[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_11;
  FlightHistory.ec.pts.PT_12[write_pos] = packet.pts.PT_12;
  FlightHistory.ec.pts.PT_12[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.PT_12;
  FlightHistory.ec.tcs.TC_1[write_pos] = packet.tcs.TC_1;
  FlightHistory.ec.tcs.TC_1[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.TC_1;
  FlightHistory.ec.tcs.TC_2[write_pos] = packet.tcs.TC_2;
  FlightHistory.ec.tcs.TC_2[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.TC_2;
  FlightHistory.ec.tcs.TC_3[write_pos] = packet.tcs.TC_3;
  FlightHistory.ec.tcs.TC_3[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.TC_3;
  FlightHistory.ec.tcs.TC_4[write_pos] = packet.tcs.TC_4;
  FlightHistory.ec.tcs.TC_4[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.TC_4;
  FlightHistory.ec.tcs.TC_5[write_pos] = packet.tcs.TC_5;
  FlightHistory.ec.tcs.TC_5[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.TC_5;
  FlightHistory.ec.tcs.TC_6[write_pos] = packet.tcs.TC_6;
  FlightHistory.ec.tcs.TC_6[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.TC_6;
  FlightHistory.ec.valve_states[write_pos] = packet.valve_states;
  FlightHistory.ec.valve_states[write_pos + FLIGHT_HISTORY_LENGTH] = packet.valve_states;
  FlightHistory.ec.ox_valve_angle[write_pos] = packet.ox_valve_angle;
  FlightHistory.ec.ox_valve_angle[write_pos + FLIGHT_HISTORY_LENGTH] = packet.ox_valve_angle;
  FlightHistory.ec.fu_valve_angle[write_pos] = packet.fu_valve_angle;
  FlightHistory.ec.fu_valve_angle[write_pos + FLIGHT_HISTORY_LENGTH] = packet.fu_valve_angle;
  FlightHistory.ec.ox_fill_level[write_pos] = packet.ox_fill_level;
  FlightHistory.ec.ox_fill_level[write_pos + FLIGHT_HISTORY_LENGTH] = packet.ox_fill_level;
  FlightHistory.ec.fu_fill_level[write_pos] = packet.fu_fill_level;
  FlightHistory.ec.fu_fill_level[write_pos + FLIGHT_HISTORY_LENGTH] = packet.fu_fill_level;
  FlightHistory.ec.n2_fill_level[write_pos] = packet.n2_fill_level;
  FlightHistory.ec.n2_fill_level[write_pos + FLIGHT_HISTORY_LENGTH] = packet.n2_fill_level;
};

void commit_packet(gse_telemetry_t packet) {
  FlightHistory.gse.pts.GSE_PT_N2_01[write_pos] = packet.pts.GSE_PT_N2_01;
  FlightHistory.gse.pts.GSE_PT_N2_01[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_N2_01;
  FlightHistory.gse.pts.GSE_PT_O2_01[write_pos] = packet.pts.GSE_PT_O2_01;
  FlightHistory.gse.pts.GSE_PT_O2_01[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_O2_01;
  FlightHistory.gse.pts.GSE_PT_N2_KBottles[write_pos] = packet.pts.GSE_PT_N2_KBottles;
  FlightHistory.gse.pts.GSE_PT_N2_KBottles[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_N2_KBottles;
  FlightHistory.gse.pts.GSE_PT_N2_Service[write_pos] = packet.pts.GSE_PT_N2_Service;
  FlightHistory.gse.pts.GSE_PT_N2_Service[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_N2_Service;
  FlightHistory.gse.pts.GSE_PT_O2_Dewar[write_pos] = packet.pts.GSE_PT_O2_Dewar;
  FlightHistory.gse.pts.GSE_PT_O2_Dewar[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_O2_Dewar;
  FlightHistory.gse.pts.GSE_PT_N2_FillLine[write_pos] = packet.pts.GSE_PT_N2_FillLine;
  FlightHistory.gse.pts.GSE_PT_N2_FillLine[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_N2_FillLine;
  FlightHistory.gse.pts.GSE_PT_O2_FillLine[write_pos] = packet.pts.GSE_PT_O2_FillLine;
  FlightHistory.gse.pts.GSE_PT_O2_FillLine[write_pos + FLIGHT_HISTORY_LENGTH] = packet.pts.GSE_PT_O2_FillLine;
  FlightHistory.gse.tcs.GSE_TC_O2_01[write_pos] = packet.tcs.GSE_TC_O2_01;
  FlightHistory.gse.tcs.GSE_TC_O2_01[write_pos + FLIGHT_HISTORY_LENGTH] = packet.tcs.GSE_TC_O2_01;
  FlightHistory.gse.valve_states[write_pos] = packet.valve_states;
  FlightHistory.gse.valve_states[write_pos + FLIGHT_HISTORY_LENGTH] = packet.valve_states;
  FlightHistory.gse.n2_kbottle_fill[write_pos] = packet.n2_kbottle_fill;
  FlightHistory.gse.n2_kbottle_fill[write_pos + FLIGHT_HISTORY_LENGTH] = packet.n2_kbottle_fill;
  FlightHistory.gse.lox_dewar_fill[write_pos] = packet.lox_dewar_fill;
  FlightHistory.gse.lox_dewar_fill[write_pos + FLIGHT_HISTORY_LENGTH] = packet.lox_dewar_fill;
  FlightHistory.gse.rg_n2_01_set_psi[write_pos] = packet.rg_n2_01_set_psi;
  FlightHistory.gse.rg_n2_01_set_psi[write_pos + FLIGHT_HISTORY_LENGTH] = packet.rg_n2_01_set_psi;
};

void commit_frame(flight_frame_t frame) {
  commit_packet(frame.gnc);
  commit_packet(frame.ec);
  commit_packet(frame.gse);
};

void update_fh_pos() {
  write_pos += 1;
  write_pos %= FLIGHT_HISTORY_LENGTH;
  read_start_pos = write_pos;
  read_end_pos = read_start_pos + FLIGHT_HISTORY_LENGTH - 1;
}

const fh_channel_t FlightHistoryChannels[] = {
  {"PT_N2_01_tank", &FlightHistory.ec.pts.PT_1},
  {"PT_N2_02_reg", &FlightHistory.ec.pts.PT_2},
  {"PT_N2_03_service", &FlightHistory.ec.pts.PT_3},
  {"PT_O2_01_tank", &FlightHistory.ec.pts.PT_4},
  {"PT_O2_02_inj", &FlightHistory.ec.pts.PT_5},
  {"PT_O2_03_venturi_upstream", &FlightHistory.ec.pts.PT_6},
  {"PT_O2_04_venturi_throat", &FlightHistory.ec.pts.PT_7},
  {"PT_FU_01_tank", &FlightHistory.ec.pts.PT_8},
  {"PT_FU_02_inj", &FlightHistory.ec.pts.PT_9},
  {"PT_FU_03_chamber", &FlightHistory.ec.pts.PT_10},
  {"PT_FU_04_igniter", &FlightHistory.ec.pts.PT_11},
  {"PT_FU_05_venturi_upstream", &FlightHistory.ec.pts.PT_12},
  {"TC_N2_01_tank", &FlightHistory.ec.tcs.TC_1},
  {"TC_O2_01_tank", &FlightHistory.ec.tcs.TC_2},
  {"TC_FU_01_inj", &FlightHistory.ec.tcs.TC_3},
  {"TC_O2_02_inj", &FlightHistory.ec.tcs.TC_4},
  {"ox_valve_angle", &FlightHistory.ec.ox_valve_angle},
  {"fu_valve_angle", &FlightHistory.ec.fu_valve_angle},
  {"ox_fill_level", &FlightHistory.ec.ox_fill_level},
  {"fu_fill_level", &FlightHistory.ec.fu_fill_level},
  {"n2_fill_level", &FlightHistory.ec.n2_fill_level},
  {"GSE_PT_N2_01", &FlightHistory.gse.pts.GSE_PT_N2_01},
  {"GSE_PT_O2_01", &FlightHistory.gse.pts.GSE_PT_O2_01},
  {"GSE_PT_N2_KBottles", &FlightHistory.gse.pts.GSE_PT_N2_KBottles},
  {"GSE_PT_N2_Service", &FlightHistory.gse.pts.GSE_PT_N2_Service},
  {"GSE_PT_O2_Dewar", &FlightHistory.gse.pts.GSE_PT_O2_Dewar},
  {"GSE_PT_N2_FillLine", &FlightHistory.gse.pts.GSE_PT_N2_FillLine},
  {"GSE_PT_O2_FillLine", &FlightHistory.gse.pts.GSE_PT_O2_FillLine},
  {"GSE_TC_O2_01", &FlightHistory.gse.tcs.GSE_TC_O2_01},
  {"n2_kbottle_fill", &FlightHistory.gse.n2_kbottle_fill},
  {"lox_dewar_fill", &FlightHistory.gse.lox_dewar_fill},
  {"rg_n2_01_set_psi", &FlightHistory.gse.rg_n2_01_set_psi},
};
const int NUM_FH_CHANNELS = (int)(sizeof(FlightHistoryChannels) / sizeof(FlightHistoryChannels[0]));
