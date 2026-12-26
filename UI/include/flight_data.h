#pragma once

#include "autoseq_protocol.h"

void init_flight_data();
void deinit_flight_data();
void flight_data_periodic();
void send_valve_command();

void command_toggle_ec_valve(int valve_idx);
void command_toggle_gse_valve(int gse_valve_idx);
void command_toggle_throttle(int throttle_idx);

const autoseq_status_t &get_autoseq_status();
bool is_autoseq_locked();
void send_autoseq_upload(const autoseq_step_t *steps, int n_steps, const autoseq_redline_t *redlines, int n_redlines,
                         uint16_t *out_crc);
void send_autoseq_ctrl(uint8_t cmd, uint16_t expected_crc);