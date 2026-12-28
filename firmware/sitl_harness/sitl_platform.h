#pragma once

#include <stddef.h>
#include <stdint.h>

namespace UDP_Socket {

typedef struct {
  uintptr_t socket;
} socket_handle_t;

void init();
socket_handle_t open_socket(int listen_port);
int read_socket(socket_handle_t socket, char *buffer, size_t buffer_size);
int send_socket(socket_handle_t socket, const char *buffer, size_t buffer_size, int dest_port);
void close_socket(socket_handle_t socket);
void cleanup();

} // namespace UDP_Socket
