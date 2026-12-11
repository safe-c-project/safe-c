// A TCP round trip on 127.0.0.1 in one process: listen, connect, accept, then
// send and recv through std::string and std::vector buffers with the safe::
// calls. The descriptors are safe::unique_fd, closed by their destructors.
// run:
#include <sys/socket.h>
#include <cstdio>
#include <string>
#include <vector>
#include <safe/fd.hpp>
int main() {
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  if (!safe::set_reuse_address(server, true))
    return 1;
  // Try ports until one is free.
  safe::address addr;
  bool bound = false;
  for (int port = 41000; port < 41100 && !bound; ++port) {
    addr = safe::address::parse("127.0.0.1", port).value();
    bound = safe::bind(server, addr).has_value();
  }
  if (!bound || !safe::listen(server, 1))
    return 3;
  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  if (!safe::connect(client, addr))
    return 4;
  auto accepted = safe::accept(server);
  if (!accepted)
    return 5;
  safe::unique_fd conn = std::move(accepted.value().first);
  std::string msg = "ping";
  if (safe::send(client, msg).value_or(0) != 4)
    return 6;
  std::vector<char> buf(16);
  std::size_t n = safe::recv(conn, buf).value_or(0);
  if (n != 4)
    return 7;
  buf.resize(n);
  if (safe::write(conn, buf).value_or(0) != 4)
    return 8;
  std::string back(4, '\0');
  if (safe::read(client, back).value_or(0) != 4)
    return 9;
  shutdown(client.get(), SHUT_RDWR);
  std::printf("%s from port %d\n", back.c_str(), addr.port());
  return back == "ping" ? 0 : 10;
}
