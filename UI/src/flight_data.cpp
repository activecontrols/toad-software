#include "flight_data.h"
#include "flight_history.h"
#include <pid_diagram.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <windows.h>

// persist socket data
SOCKET sock = INVALID_SOCKET;
SOCKET cmd_sock = INVALID_SOCKET;
struct sockaddr_in cmd_dest_addr;

// Commanded valve bitmask (kept separate from telemetry-driven display states)
// and latest onboard autosequencer status received over UDP :9000.
static uint32_t g_cmd_valve_mask = 0;
static bool g_cmd_mask_initialized = false;
static bool g_telem_synced = false;
static autoseq_status_t g_autoseq_status = {};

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

// Extended 164-byte sim telemetry packet appending onboard autoseq status.
struct sim_autoseq_telemetry_packet {
  ec_telemetry_t ec;
  gse_telemetry_t gse;
  autoseq_status_t autoseq;
};
#pragma pack(pop)

static_assert(sizeof(gse_telemetry_t) == 48, "gse_telemetry_t must remain 48 bytes");
static_assert(sizeof(sim_autoseq_telemetry_packet) == 164, "sim_autoseq_telemetry_packet must remain 164 bytes");

// Seed g_cmd_valve_mask once from the P&ID defaults before any telemetry arrives.
static void ensure_cmd_mask_init() {
  if (g_cmd_mask_initialized) {
    return;
  }
  g_cmd_valve_mask = 0;
  for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
    if (pid_diagram.valves[i].state == VALVE_OPEN) {
      g_cmd_valve_mask |= (1u << i);
    }
  }
  for (int i = 0; i < NUM_GSE_VALVES; i++) {
    if (gse_diagram.valves[i].state == VALVE_OPEN) {
      g_cmd_valve_mask |= (1u << (18 + i));
    }
  }
  g_cmd_mask_initialized = true;
}

// Closed-loop valve display: update P&ID valve states strictly from vehicle/GSE
// telemetry so manual commands, autosequences, and aborts all render truthfully.
static void sync_valves_from_telemetry(uint32_t ec_mask, uint32_t gse_mask, float ox_deg, float fu_deg) {
  for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
    pid_diagram.valves[i].state = ((ec_mask >> i) & 1u) ? VALVE_OPEN : VALVE_CLOSE;
  }
  for (int i = 0; i < NUM_GSE_VALVES; i++) {
    gse_diagram.valves[i].state = ((gse_mask >> i) & 1u) ? VALVE_OPEN : VALVE_CLOSE;
  }
  // Keep commanded mask aligned on first packet and while autoseq/abort drives the vehicle
  if (!g_telem_synced || is_autoseq_locked()) {
    g_cmd_valve_mask = (ec_mask & 0xFFFFu) | ((gse_mask & 0x7Fu) << 18);
    g_cmd_mask_initialized = true;
    pid_diagram.throttle_valves[0].commanded_open = (ox_deg > 5.0f);
    pid_diagram.throttle_valves[1].commanded_open = (fu_deg > 5.0f);
    g_telem_synced = true;
  }
}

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
    sync_valves_from_telemetry(combined_telem.ec.valve_states, combined_telem.gse.valve_states,
                               combined_telem.ec.ox_valve_angle, combined_telem.ec.fu_valve_angle);
  } else if (last_bytes == (int)sizeof(sim_autoseq_telemetry_packet)) {
    sim_autoseq_telemetry_packet pkt;
    memcpy(&pkt, latest_buf, sizeof(pkt));
    g_autoseq_status = pkt.autoseq;
    commit_packet(pkt.ec);
    commit_packet(pkt.gse);
    update_fh_pos();
    sync_valves_from_telemetry(pkt.ec.valve_states, pkt.gse.valve_states, pkt.ec.ox_valve_angle,
                               pkt.ec.fu_valve_angle);
  } else if (last_bytes == (int)sizeof(sim_telemetry_packet)) {
    sim_telemetry_packet pkt;
    memcpy(&pkt, latest_buf, sizeof(pkt));
    commit_packet(pkt.ec);
    commit_packet(pkt.gse);
    update_fh_pos();
    sync_valves_from_telemetry(pkt.ec.valve_states, pkt.gse.valve_states, pkt.ec.ox_valve_angle,
                               pkt.ec.fu_valve_angle);
  } else if (last_bytes == (int)sizeof(ec_telemetry_t)) {
    ec_telemetry_t ec_pkt;
    memcpy(&ec_pkt, latest_buf, sizeof(ec_pkt));
    commit_packet(ec_pkt);
    update_fh_pos();
    for (int i = 0; i < NUM_SV_BV_VALVES; i++) {
      pid_diagram.valves[i].state = ((ec_pkt.valve_states >> i) & 1u) ? VALVE_OPEN : VALVE_CLOSE;
    }
  } else if (last_bytes > 0) {
    printf("rcv size error - update the matlab code: %d %zu\n", last_bytes, sizeof(sim_autoseq_telemetry_packet));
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

static_assert(sizeof(valve_command_packet) == 16, "valve_command_packet must remain 16 bytes");

void send_valve_command() {
  if (cmd_sock == INVALID_SOCKET || is_autoseq_locked()) {
    return;
  }
  ensure_cmd_mask_init();
  valve_command_packet cmd = {};
  cmd.commanded_valves = g_cmd_valve_mask;
  cmd.ox_throttle = pid_diagram.throttle_valves[0].commanded_open ? 1.0f : 0.0f;
  cmd.fu_throttle = pid_diagram.throttle_valves[1].commanded_open ? 1.0f : 0.0f;
  cmd.gse_reg_set_psi = gse_diagram.rg_n2_02_set_psi;

  sendto(cmd_sock, (const char *)&cmd, sizeof(cmd), 0, (struct sockaddr *)&cmd_dest_addr, sizeof(cmd_dest_addr));
}

// Manual valve/throttle toggle helpers: mutate only g_cmd_valve_mask (never the
// displayed valve.state directly) and block all manual commands during autoseq/abort.
void command_toggle_ec_valve(int valve_idx) {
  if (is_autoseq_locked() || valve_idx < 0 || valve_idx >= NUM_SV_BV_VALVES) {
    return;
  }
  ensure_cmd_mask_init();
  g_cmd_valve_mask ^= (1u << valve_idx);
  send_valve_command();
}

void command_toggle_gse_valve(int gse_valve_idx) {
  if (is_autoseq_locked() || gse_valve_idx < 0 || gse_valve_idx >= NUM_GSE_VALVES) {
    return;
  }
  ensure_cmd_mask_init();
  g_cmd_valve_mask ^= (1u << (18 + gse_valve_idx));
  send_valve_command();
}

void command_toggle_throttle(int throttle_idx) {
  if (is_autoseq_locked() || throttle_idx < 0 || throttle_idx >= 2) {
    return;
  }
  pid_diagram.throttle_valves[throttle_idx].commanded_open = !pid_diagram.throttle_valves[throttle_idx].commanded_open;
  send_valve_command();
}

// --- Autosequencer status accessors & binary UDP (:9001) TX helpers ---
const autoseq_status_t &get_autoseq_status() { return g_autoseq_status; }

bool is_autoseq_locked() {
  return (g_autoseq_status.state == SEQ_RUNNING || g_autoseq_status.state == SEQ_ABORTING);
}

// Pack and transmit [autoseq_upload_hdr_t | steps[] | redlines[]] with CRC-16/CCITT.
void send_autoseq_upload(const autoseq_step_t *steps, int n_steps, const autoseq_redline_t *redlines, int n_redlines,
                         uint16_t *out_crc) {
  if (cmd_sock == INVALID_SOCKET || n_steps <= 0 || n_steps > AUTOSEQ_MAX_STEPS || n_redlines < 0 ||
      n_redlines > AUTOSEQ_MAX_REDLINES) {
    return;
  }

  size_t steps_bytes = (size_t)n_steps * sizeof(autoseq_step_t);
  size_t redlines_bytes = (size_t)n_redlines * sizeof(autoseq_redline_t);
  size_t total_bytes = sizeof(autoseq_upload_hdr_t) + steps_bytes + redlines_bytes;

  std::vector<uint8_t> buf(total_bytes, 0);
  memcpy(buf.data() + sizeof(autoseq_upload_hdr_t), steps, steps_bytes);
  if (redlines_bytes > 0) {
    memcpy(buf.data() + sizeof(autoseq_upload_hdr_t) + steps_bytes, redlines, redlines_bytes);
  }

  uint16_t crc = autoseq_crc16(buf.data() + sizeof(autoseq_upload_hdr_t), steps_bytes + redlines_bytes);
  autoseq_upload_hdr_t hdr = {};
  hdr.magic = AUTOSEQ_MAGIC;
  hdr.msg_type = AUTOSEQ_MSG_UPLOAD;
  hdr.num_steps = (uint8_t)n_steps;
  hdr.num_redlines = (uint8_t)n_redlines;
  hdr.crc16 = crc;
  memcpy(buf.data(), &hdr, sizeof(hdr));

  if (out_crc != nullptr) {
    *out_crc = crc;
  }

  sendto(cmd_sock, (const char *)buf.data(), (int)buf.size(), 0, (struct sockaddr *)&cmd_dest_addr,
         sizeof(cmd_dest_addr));
}

// Transmit an 8-byte autoseq control command (DISARM / ARM / START / ABORT / RESET).
void send_autoseq_ctrl(uint8_t cmd, uint16_t expected_crc) {
  if (cmd_sock == INVALID_SOCKET) {
    return;
  }
  autoseq_ctrl_pkt_t pkt = {};
  pkt.magic = AUTOSEQ_MAGIC;
  pkt.msg_type = AUTOSEQ_MSG_CTRL;
  pkt.cmd = cmd;
  pkt.expected_crc16 = expected_crc;
  sendto(cmd_sock, (const char *)&pkt, sizeof(pkt), 0, (struct sockaddr *)&cmd_dest_addr, sizeof(cmd_dest_addr));
}