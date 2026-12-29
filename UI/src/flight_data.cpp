#include "flight_data.h"
#include "flight_history.h"
#include "sitl_platform.h"
#include "string.h"
#include <stdio.h>

UDP_Socket::socket_handle_t sock;

#define ESCAPE_CHAR '\\'
#define END_CHAR '\n'
#define CR_CHAR '\r'
#define BACKSPACE_CHAR '\b'

flight_frame_t combined_telem;

bool escaped = false;
#define MAX_FLIGHT_CMD_LEN 1024
uint8_t flight_command_buffer[MAX_FLIGHT_CMD_LEN];
int flight_command_buffer_pos = 0;

int current_buf_len = 0;
char concat_msg_buf[OUT_BUF_SIZE];

void init_flight_data() {
  UDP_Socket::init();
  sock = UDP_Socket::open_socket(8001);
}

void deinit_flight_data() {
  UDP_Socket::close_socket(sock);
  UDP_Socket::cleanup();
}

void process_cmd(uint8_t *cmd_buf, int cmd_len) {
  if (cmd_len == sizeof(combined_telem) + 3 && cmd_buf[0] == 't' && cmd_buf[1] == 'r' &&
      cmd_buf[2] == ' ') { // "tr:***"
    memcpy(&combined_telem, &cmd_buf[3], sizeof(combined_telem));

    // TODO - add support for partial packets
    // TODO - add support for load/save from file
    commit_frame(combined_telem);
    update_fh_pos();
    // reply_with_heartbeat(); // TODO - turn this back on
  } else {
    cmd_buf[cmd_len] = '\0';
    printf("%s\n", cmd_buf);
    int msg_len = cmd_len + 1; // +1 for \n

    if (current_buf_len > 0) {
      concat_msg_buf[current_buf_len - 1] = '\n';
    }
    if (current_buf_len + msg_len >= OUT_BUF_SIZE) {
      int half = current_buf_len / 2;
      // Shift second half to the front
      memmove(concat_msg_buf, concat_msg_buf + half, current_buf_len - half + 1); // +1 for the '\0'
      current_buf_len = half;
    }
    strncat(concat_msg_buf, (char *)cmd_buf, OUT_BUF_SIZE - current_buf_len - 1);
    strncat(concat_msg_buf, "\n", OUT_BUF_SIZE - current_buf_len - 1);
    current_buf_len += msg_len;
    concat_msg_buf[current_buf_len - 1] = '\0';
  }
}

// TODO - merge these with the functions in CommandRouter if possible
void flight_command_encode(uint8_t c) {
  if (c == END_CHAR && !escaped) { // true end
    process_cmd(flight_command_buffer, flight_command_buffer_pos);
    flight_command_buffer_pos = 0;
  } else if (c == CR_CHAR && !escaped) { // true carriage return
    // do nothing - we aren't a typewriter, no need to carriage return
  } else if (c == BACKSPACE_CHAR && !escaped) { // true backspace
    if (flight_command_buffer_pos > 0) {
      flight_command_buffer_pos -= 1;
    }
  } else if (c == ESCAPE_CHAR && !escaped) { // true escape start
    escaped = true;
  } else { // we might still be escaped here but if it isn't followed by a special character we will just ignore it...
    flight_command_buffer[flight_command_buffer_pos] = c;
    flight_command_buffer_pos++;
    escaped = false;
    if (flight_command_buffer_pos == MAX_FLIGHT_CMD_LEN) {
      // something went wrong and we never saw a non-escaped END_CHAR so just go back to 0 and try again
      flight_command_buffer_pos = 0;
    }
  }
}

void flight_data_periodic() {
  char fv_read_buf[MAX_FLIGHT_CMD_LEN];

  int bytes = UDP_Socket::read_socket(sock, fv_read_buf, sizeof(fv_read_buf));
  for (int i = 0; i < bytes; i++) {
    flight_command_encode(fv_read_buf[i]);
  }
}

void write_serial_to_fv(char *data) {
  UDP_Socket::send_socket(sock, data, strlen(data), 8000);
  UDP_Socket::send_socket(sock, "\n", 1, 8000);
}