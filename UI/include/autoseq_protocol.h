#pragma once

#include <stddef.h>
#include <stdint.h>

#define AUTOSEQ_MAGIC 0xA55Au
#define AUTOSEQ_MSG_UPLOAD 1u
#define AUTOSEQ_MSG_CTRL 2u
#define AUTOSEQ_MAX_STEPS 48
#define AUTOSEQ_MAX_REDLINES 12

enum autoseq_opcode_t : uint8_t {
  SEQ_OP_SET_VALVE = 0,    // target = valve_bit (0..15 EC, 18..23 GSE), param_u8 = 0(CLOSE)/1(OPEN)
  SEQ_OP_SET_THROTTLE = 1, // target = 0(BV-O2-04 OX) / 1(BV-FU-04 FU), val1 = pct (0..100, instantaneous)
  SEQ_OP_SET_SPARK = 2,    // param_u8 = 0(OFF)/1(ON) -> drives IGN bit 17
  SEQ_OP_CHECK_COND = 3,   // target = FlightHistoryChannels idx, param_u8 = 0(>=)/1(<=), val1 = threshold
};

enum autoseq_state_t : uint8_t {
  SEQ_IDLE = 0,
  SEQ_LOADED = 1,
  SEQ_ARMED = 2,
  SEQ_RUNNING = 3,
  SEQ_COMPLETE = 4,
  SEQ_ABORTING = 5,
  SEQ_ABORTED = 6,
};

enum autoseq_ctrl_cmd_t : uint8_t {
  SEQ_CMD_DISARM = 0,
  SEQ_CMD_ARM = 1,
  SEQ_CMD_START = 2,
  SEQ_CMD_ABORT = 3,
  SEQ_CMD_RESET = 4,
};

enum autoseq_abort_reason_t : uint8_t {
  ABORT_NONE = 0,
  ABORT_OPERATOR = 1,
  ABORT_CHECK_FAIL = 2,
  ABORT_REDLINE = 3,
};

#pragma pack(push, 1)
struct autoseq_step_t {
  uint32_t t_ms;
  uint8_t opcode;
  uint8_t target;
  uint8_t param_u8;
  uint8_t reserved;
  float val1;
};

struct autoseq_redline_t {
  uint8_t channel_idx;
  uint8_t op; // 0 = >=, 1 = <=
  uint16_t persist_ms;
  float limit;
  float reserved;
};

struct autoseq_upload_hdr_t {
  uint16_t magic;
  uint8_t msg_type;
  uint8_t num_steps;
  uint8_t num_redlines;
  uint8_t reserved;
  uint16_t crc16;
};

struct autoseq_ctrl_pkt_t {
  uint16_t magic;
  uint8_t msg_type;
  uint8_t cmd;
  uint16_t expected_crc16;
  uint16_t reserved;
};

struct autoseq_status_t {
  uint8_t state;
  uint8_t current_step;
  uint8_t num_steps;
  uint8_t abort_reason;
  uint8_t abort_trigger_idx;
  uint8_t flags; // bit 0 = spark_active
  uint16_t loaded_seq_crc;
  float seq_elapsed_s;
  float abort_elapsed_s;
};
#pragma pack(pop)

static_assert(sizeof(autoseq_step_t) == 12, "autoseq_step_t wire size mismatch");
static_assert(sizeof(autoseq_redline_t) == 12, "autoseq_redline_t wire size mismatch");
static_assert(sizeof(autoseq_upload_hdr_t) == 8, "autoseq_upload_hdr_t wire size mismatch");
static_assert(sizeof(autoseq_ctrl_pkt_t) == 8, "autoseq_ctrl_pkt_t wire size mismatch");
static_assert(sizeof(autoseq_status_t) == 16, "autoseq_status_t wire size mismatch");

// CRC-16/CCITT-FALSE (Poly 0x1021, Init 0xFFFF) ? matches AutosequenceParser.m bit-for-bit
inline uint16_t autoseq_crc16(const uint8_t *data, size_t len) {
  uint16_t crc = 0xFFFFu;
  for (size_t i = 0; i < len; i++) {
    crc ^= (uint16_t)((uint16_t)data[i] << 8);
    for (int b = 0; b < 8; b++) {
      if (crc & 0x8000u) {
        crc = (uint16_t)((crc << 1) ^ 0x1021u);
      } else {
        crc = (uint16_t)(crc << 1);
      }
    }
  }
  return crc;
}
