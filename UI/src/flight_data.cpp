#include "flight_history.h"
#include <pid_diagram.h>
#include <stdio.h>
#include <windows.h>

// persist socket data
SOCKET sock = INVALID_SOCKET;
SOCKET cmd_sock = INVALID_SOCKET;
struct sockaddr_in cmd_dest_addr;

void init_flight_data() {
  // setup socket
  WSADATA wsa;
  WSAStartup(MAKEWORD(2, 2), &wsa);

  sock = socket(AF_INET, SOCK_DGRAM, 0);

  if (sock < 0) {
    printf("Error creating socket...");
    return;
  }

  // Make socket nonblocking
  u_long mode = 1;
  ioctlsocket(sock, FIONBIO, &mode);

  // Bind to localhost:9000
  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));

  addr.sin_family = AF_INET;
  addr.sin_port = htons(9000);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  // use INADDR_ANY instead if desired

  if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    printf("Error binding socket...");
    return;
  }
}

void deinit_flight_data() {
  closesocket(sock);
  WSACleanup();
}

void flight_data_periodic() {
  struct sockaddr_in sender;
  int sender_len = sizeof(sender);

  flight_frame_t combined_telem;

  int bytes =
      recvfrom(sock, (char *)&combined_telem, sizeof(combined_telem), 0, (struct sockaddr *)&sender, &sender_len);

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
    printf("rcv size error - update the matlab code: %d %d\n", bytes, sizeof(combined_telem));
  }
}

struct valve_command_packet {
  uint32_t commanded_valves;
  float ox_throttle;
  float fu_throttle;
};

void send_valve_command() {
  if (cmd_sock == INVALID_SOCKET) {
    return;
  }
  valve_command_packet cmd = {};

  // TODO PABLO - check this over, particulary whether 1 = VALVE_OPEN or VALVE_CLOSE
  for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
    if (pid_diagram.valves[i].state == VALVE_CLOSE) {
      cmd.commanded_valves |= (1 << i);
    }
  }

  // TODO PABLO - rewite this to mean what you want it to mean
  // Throttle positions (binary 0.0 or 1.0)
  // cmd.ox_throttle = valve_states[BV_O2_04_IDX] ? 1.0f : 0.0f;
  // cmd.fu_throttle = valve_states[BV_FU_04_IDX] ? 1.0f : 0.0f;

  sendto(cmd_sock, (const char *)&cmd, sizeof(cmd), 0, (struct sockaddr *)&cmd_dest_addr, sizeof(cmd_dest_addr));
}