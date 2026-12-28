#include "flight_history.h"
#include "sitl_platform.h"
#include "string.h"
#include <stdio.h>

UDP_Socket::socket_handle_t sock;

void init_flight_data() {
  UDP_Socket::init();
  sock = UDP_Socket::open_socket(8001);
}

void deinit_flight_data() {
  UDP_Socket::close_socket(sock);
  UDP_Socket::cleanup();
}

void flight_data_periodic() {

  flight_frame_t combined_telem;

  int bytes = UDP_Socket::read_socket(sock, (char *)&combined_telem, sizeof(combined_telem));

  // MATLAB CODE
  // pt_vec = [X_cur(1), X_cur(3), X_cur(4), X_cur(11), X_cur(12), X_cur(13)] / 6895;
  // valve_vec = [ U(1), U(2), U(3), U(4), U(5), U(9), U(10), U(11), U(12) ] > 0;
  // pkt = [ typecast(single(pt_vec), "uint8"), uint8(valve_vec), uint8([ 0, 0, 0 ]) ];
  // write(u, pkt, "127.0.0.1", 9000);

  if (bytes == sizeof(combined_telem)) {
    // TODO - add support for partial packets
    // TODO - add support for load/save from file
    commit_frame(combined_telem);
    update_fh_pos();
  } else if (bytes >= 0) {
    printf("%c", ((char *)&combined_telem)[0]);
    // printf("rcv size error - update the matlab code: %d %d\n", bytes, sizeof(combined_telem));
  }
}

void write_serial_to_fv(char *data) {
  UDP_Socket::send_socket(sock, data, strlen(data), 8000);
  UDP_Socket::send_socket(sock, "\n", 1, 8000);
}