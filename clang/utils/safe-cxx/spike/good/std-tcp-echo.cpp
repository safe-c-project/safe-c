// A TCP echo over loopback with safe-cxx-std only: safe::resolve for the
// address, safe::socket, safe::bind, safe::connect and safe::accept for the
// descriptors, all closed by their unique_fd destructors.
// run:
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <safe/fd.hpp>
#include <safe/net.hpp>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

int main() {
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  int one = 1;
  setsockopt(server.get(), SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  // Try ports until one is free.
  std::vector<sockaddr_storage> addrs;
  bool bound = false;
  for (std::uint16_t port = 41200; port < 41300 && !bound; ++port) {
    auto r = safe::resolve("127.0.0.1", port);
    if (!r)
      return 1;
    addrs = std::move(r.value());
    bound = !addrs.empty() && safe::bind(server, addrs[0]).has_value();
  }
  if (!bound || listen(server.get(), 1) != 0)
    return 2;

  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  if (!safe::connect(client, addrs[0]))
    return 3;
  sockaddr_storage peer{};
  socklen_t len = 0;
  auto accepted = safe::accept(server, peer, len);
  if (!accepted || peer.ss_family != AF_INET || len != sizeof(sockaddr_in))
    return 4;
  safe::unique_fd conn = std::move(accepted.value());

  std::string msg = "ping";
  if (send(client.get(), msg.data(), msg.size(), 0) != 4)
    return 5;
  std::vector<char> buf(16);
  ssize_t n = recv(conn.get(), buf.data(), buf.size(), 0);
  if (n != 4)
    return 6;
  buf.resize(n);
  if (send(conn.get(), buf.data(), buf.size(), 0) != 4)
    return 7;
  std::string back(4, '\0');
  if (recv(client.get(), back.data(), back.size(), 0) != 4)
    return 8;
  std::printf("%s\n", back.c_str());
  return back == "ping" ? 0 : 9;
}
