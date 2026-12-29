#pragma once

#define OUT_BUF_SIZE 32768
extern char concat_msg_buf[OUT_BUF_SIZE]; // for serial msgs

void init_flight_data();
void deinit_flight_data();
void flight_data_periodic();
void write_serial_to_fv(char *data);