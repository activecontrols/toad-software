#pragma once

void init_flight_data();
void deinit_flight_data();
void flight_data_periodic();
void write_serial_to_fv(char *data);