#include "sitl_platform.h"

#include <stdio.h>
#include <stdlib.h>

#include <winsock2.h>
#include <ws2tcpip.h>

namespace UDP_Socket {

void init() {
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    printf("WSAStartup failed\n");
    abort();
  }
}

socket_handle_t open_socket(int listen_port) {
  // Create UDP socket
  SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

  if (sock == INVALID_SOCKET) {
    printf("Socket creation failed: %d\n", WSAGetLastError());
    abort();
  }

  // Nonblocking
  u_long mode = 1;
  ioctlsocket(sock, FIONBIO, &mode);

  // Bind to localhost listening port
  sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(listen_port);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  if (bind(sock, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
    printf("Bind failed on port %d: %d\n", listen_port, WSAGetLastError());
    closesocket(sock);
    abort();
  }

  return {(uintptr_t)sock};
}

int read_socket(socket_handle_t socket, char *buffer, size_t buffer_size) {
  int received = recvfrom((SOCKET)socket.socket, buffer, (int)buffer_size, 0, NULL, NULL);

  if (received == SOCKET_ERROR) {
    int error = WSAGetLastError();

    if (error != WSAEWOULDBLOCK) {
      printf("recvfrom error: %d\n", error);
    }
  }

  return received;
}

int send_socket(socket_handle_t socket, const char *buffer, size_t buffer_size, int dest_port) {
  sockaddr_in dest = {};
  dest.sin_family = AF_INET;
  dest.sin_port = htons(dest_port);
  dest.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  int sent = sendto((SOCKET)socket.socket, buffer, (int)buffer_size, 0, (sockaddr *)&dest, sizeof(dest));
  printf("Sending %d bytes.", sent);

  if (sent == SOCKET_ERROR) {
    int error = WSAGetLastError();

    if (error != WSAEWOULDBLOCK) {
      printf("sendto error: %d\n", error);
    }
  }

  return sent;
}

void close_socket(socket_handle_t socket) {
  closesocket((SOCKET)socket.socket);
}

void cleanup() {
  WSACleanup();
}

} // namespace UDP_Socket