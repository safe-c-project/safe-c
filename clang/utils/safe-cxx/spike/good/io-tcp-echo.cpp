// A TCP round trip on 127.0.0.1 in one process: listen, connect, accept, then
// send and recv through std::string and std::vector buffers.
// run:
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>
#include <string>
#include <vector>
int main() {
  int server = socket(AF_INET, SOCK_STREAM, 0);
  if (server < 0)
    return 1;
  int one = 1;
  setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1)
    return 2;
  // Try ports until one is free.
  bool bound = false;
  for (int port = 41000; port < 41100 && !bound; ++port) {
    addr.sin_port = htons(port);
    bound = bind(server, reinterpret_cast<sockaddr *>(&addr), sizeof addr) == 0;
  }
  if (!bound || listen(server, 1) != 0)
    return 3;
  int client = socket(AF_INET, SOCK_STREAM, 0);
  if (connect(client, reinterpret_cast<const sockaddr *>(&addr), sizeof addr) != 0)
    return 4;
  int conn = accept(server, nullptr, nullptr);
  if (conn < 0)
    return 5;
  std::string msg = "ping";
  if (send(client, msg.data(), msg.size(), 0) != 4)
    return 6;
  std::vector<char> buf(16);
  ssize_t n = recv(conn, buf.data(), buf.size(), 0);
  if (n != 4)
    return 7;
  buf.resize(n);
  if (write(conn, buf.data(), buf.size()) != 4)
    return 8;
  std::string back(4, '\0');
  if (read(client, back.data(), back.size()) != 4)
    return 9;
  shutdown(client, SHUT_RDWR);
  close(client);
  close(conn);
  close(server);
  std::printf("%s from port %d\n", back.c_str(), ntohs(addr.sin_port));
  return back == "ping" ? 0 : 10;
}
