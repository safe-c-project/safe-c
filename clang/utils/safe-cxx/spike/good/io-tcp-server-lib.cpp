// What a server needs beyond a round trip: a non-blocking connect finished with
// poll and SO_ERROR, read timeouts, the peer's address, error codes and their messages,
// stderr and flushing, and SIGPIPE ignored, all through the safe:: calls.
// run:
#include <poll.h>
#include <sys/socket.h>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <print>
#include <string>
#include <system_error>
#include <vector>
#include <safe/fd.hpp>

std::string peer_ip(const safe::unique_fd &fd) {
  auto peer = safe::peer_address(fd);
  if (!peer)
    return "?";
  std::string s = peer->to_string();
  return s.substr(0, s.rfind(':'));
}

int main() {
  safe::ignore_sigpipe();
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  if (!safe::set_reuse_address(server, true))
    return 1;
  safe::address addr;
  bool bound = false;
  for (int port = 41100; port < 41200 && !bound; ++port) {
    addr = safe::address::parse("127.0.0.1", port).value();
    bound = safe::bind(server, addr).has_value();
  }
  if (!bound || !safe::listen(server, 1))
    return 1;

  // Connect without blocking, then wait for it with a deadline.
  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  if (!safe::set_nonblocking(client, true))
    return 2;
  if (auto c = safe::connect(client, addr);
      !c && c.error() != std::errc::operation_in_progress) {
    std::println(stderr, "connect: {}", c.error().message());
    return 3;
  }
  std::array<safe::pollfd_entry, 1> fds{safe::pollfd_entry(client, POLLOUT)};
  auto out = safe::poll(fds, std::chrono::milliseconds(2000));
  if (!out || (*out)[0] == 0)
    return 4;
  if (!safe::socket_error(client))
    return 5;
  if (!safe::set_nonblocking(client, false))
    return 2;

  auto accepted = safe::accept(server);
  if (!accepted)
    return 6;
  safe::unique_fd conn = std::move(accepted->first);
  std::string ip = accepted->second.to_string();
  ip = ip.substr(0, ip.rfind(':'));

  // A read that times out fails with resource_unavailable_try_again (EAGAIN).
  if (!safe::set_timeout(conn, std::chrono::milliseconds(100),
                         std::chrono::milliseconds(0)))
    return 8;
  std::vector<char> buf(16);
  auto n = safe::recv(conn, buf);
  bool timed_out =
      !n && n.error() == std::errc::resource_unavailable_try_again;
  std::vector<safe::pollfd_entry> many;
  many.push_back(safe::pollfd_entry(conn, POLLIN));
  auto revents = safe::poll(many, std::chrono::milliseconds(0));
  int ready = 0;
  if (revents)
    for (short r : *revents)
      ready += r != 0;

  std::println("peer {} via getpeername {}, timed out {}, ready {}",
               peer_ip(client) == "127.0.0.1" ? "ok" : "bad", peer_ip(conn),
               timed_out, ready);
  std::fflush(stdout);
  std::print(stderr, "{}\n", "done");
  std::fflush(stderr);
  return timed_out && ready == 0 && ip == "127.0.0.1" ? 0 : 7;
}
