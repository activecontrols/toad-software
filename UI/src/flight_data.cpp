#include "flight_data.h"
#include "flight_history.h"
#include <pid_diagram.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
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

  int rcvbuf = 4096;
  setsockopt(sock, SOL_SOCKET, SO_RCVBUF, (const char *)&rcvbuf, sizeof(rcvbuf));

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

  cmd_sock = socket(AF_INET, SOCK_DGRAM, 0);
  memset(&cmd_dest_addr, 0, sizeof(cmd_dest_addr));
  cmd_dest_addr.sin_family = AF_INET;
  cmd_dest_addr.sin_port = htons(9001);
  cmd_dest_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
}

void deinit_flight_data() {
  if (sock != INVALID_SOCKET) {
    closesocket(sock);
  }
  if (cmd_sock != INVALID_SOCKET) {
    closesocket(cmd_sock);
  }
  WSACleanup();
}

#pragma pack(push, 1)
struct sim_telemetry_packet {
  ec_telemetry_t ec;
  gse_telemetry_t gse;
};
#pragma pack(pop)

void flight_data_periodic() {
  struct sockaddr_in sender;
  uint8_t temp_buf[1024];
  uint8_t latest_buf[1024];
  int last_bytes = 0;

  while (true) {
    int sender_len = sizeof(sender);
    int bytes = recvfrom(sock, (char *)temp_buf, sizeof(temp_buf), 0, (struct sockaddr *)&sender, &sender_len);
    if (bytes <= 0) {
      break;
    }
    if (bytes <= (int)sizeof(latest_buf)) {
      memcpy(latest_buf, temp_buf, bytes);
      last_bytes = bytes;
    }
  }

  if (last_bytes == (int)sizeof(flight_frame_t)) {
    flight_frame_t combined_telem;
    memcpy(&combined_telem, latest_buf, sizeof(combined_telem));
    commit_frame(combined_telem);
    update_fh_pos();
  } else if (last_bytes == (int)sizeof(sim_telemetry_packet)) {
    sim_telemetry_packet pkt;
    memcpy(&pkt, latest_buf, sizeof(pkt));
    commit_packet(pkt.ec);
    commit_packet(pkt.gse);
    update_fh_pos();
  } else if (last_bytes == (int)sizeof(ec_telemetry_t)) {
    ec_telemetry_t ec_pkt;
    memcpy(&ec_pkt, latest_buf, sizeof(ec_pkt));
    commit_packet(ec_pkt);
    update_fh_pos();
  } else if (last_bytes > 0) {
    printf("rcv size error - update the matlab code: %d %zu\n", last_bytes, sizeof(sim_telemetry_packet));
  }
}

#pragma pack(push, 1)
struct valve_command_packet {
  uint32_t commanded_valves;
  float ox_throttle;
  float fu_throttle;
  float gse_reg_set_psi;
};
#pragma pack(pop)

void send_valve_command() {
  if (cmd_sock == INVALID_SOCKET) {
    return;
  }
  valve_command_packet cmd = {};

  for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
    if (pid_diagram.valves[i].state == VALVE_OPEN) {
      cmd.commanded_valves |= (1u << i);
    }
  }
  for (int i = 0; i < NUM_GSE_VALVES; i++) {
    if (gse_diagram.valves[i].state == VALVE_OPEN) {
      cmd.commanded_valves |= (1u << (18 + i));
    }
  }

  cmd.ox_throttle = pid_diagram.throttle_valves[0].commanded_open ? 1.0f : 0.0f;
  cmd.fu_throttle = pid_diagram.throttle_valves[1].commanded_open ? 1.0f : 0.0f;
  cmd.gse_reg_set_psi = gse_diagram.rg_n2_01_set_psi;

  sendto(cmd_sock, (const char *)&cmd, sizeof(cmd), 0, (struct sockaddr *)&cmd_dest_addr, sizeof(cmd_dest_addr));
}