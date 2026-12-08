// A TCP round trip on 127.0.0.1 in one process: listen, connect, accept, then
// send and recv through std::string and std::vector buffers. The descriptors
// are safe::unique_fd, closed by their destructors.
// run:
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>
#include <string>
#include <vector>
#include <safe/fd.hpp>
int main() {
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  int one = 1;
  setsockopt(server.get(), SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  if (inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) != 1)
    return 2;
  // Try ports until one is free.
  bool bound = false;
  for (int port = 41000; port < 41100 && !bound; ++port) {
    addr.sin_port = htons(port);
    bound = bind(server.get(), reinterpret_cast<sockaddr *>(&addr), sizeof addr) == 0;
  }
  if (!bound || listen(server.get(), 1) != 0)
    return 3;
  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  if (connect(client.get(), reinterpret_cast<const sockaddr *>(&addr), sizeof addr) != 0)
    return 4;
  auto accepted = safe::accept(server);
  if (!accepted)
    return 5;
  safe::unique_fd conn = std::move(accepted.value().first);
  std::string msg = "ping";
  if (send(client.get(), msg.data(), msg.size(), 0) != 4)
    return 6;
  std::vector<char> buf(16);
  ssize_t n = recv(conn.get(), buf.data(), buf.size(), 0);
  if (n != 4)
    return 7;
  buf.resize(n);
  if (write(conn.get(), buf.data(), buf.size()) != 4)
    return 8;
  std::string back(4, '\0');
  if (read(client.get(), back.data(), back.size()) != 4)
    return 9;
  shutdown(client.get(), SHUT_RDWR);
  std::printf("%s from port %d\n", back.c_str(), ntohs(addr.sin_port));
  return back == "ping" ? 0 : 10;
}
