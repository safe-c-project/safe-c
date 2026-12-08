// What a server needs beyond a round trip: a non-blocking connect finished with
// poll and SO_ERROR, read timeouts, the peer's address, errno and its message,
// stderr and flushing, and SIGPIPE ignored.
// run:
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <array>
#include <cerrno>
#include <cstdio>
#include <print>
#include <string>
#include <system_error>
#include <vector>
#include <safe/fd.hpp>

std::string peer_ip(int fd) {
  sockaddr_in peer{};
  socklen_t len = sizeof peer;
  if (getpeername(fd, reinterpret_cast<sockaddr *>(&peer), &len) != 0)
    return "?";
  std::string ip(INET_ADDRSTRLEN, '\0');
  if (inet_ntop(AF_INET, &peer.sin_addr, ip.data(), ip.size()) == nullptr)
    return "?";
  ip.resize(ip.find('\0'));
  return ip;
}

int main() {
  signal(SIGPIPE, SIG_IGN);
  safe::unique_fd server = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  int one = 1;
  setsockopt(server.get(), SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
  bool bound = false;
  for (int port = 41100; port < 41200 && !bound; ++port) {
    addr.sin_port = htons(port);
    bound = bind(server.get(), reinterpret_cast<sockaddr *>(&addr), sizeof addr) == 0;
  }
  if (!bound || listen(server.get(), 1) != 0)
    return 1;

  // Connect without blocking, then wait for it with a deadline.
  safe::unique_fd client = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  int flags = fcntl(client.get(), F_GETFL);
  if (fcntl(client.get(), F_SETFL, flags | O_NONBLOCK) != 0)
    return 2;
  if (connect(client.get(), reinterpret_cast<const sockaddr *>(&addr), sizeof addr) != 0 &&
      errno != EINPROGRESS) {
    std::println(stderr, "connect: {}", std::generic_category().message(errno));
    return 3;
  }
  std::array<pollfd, 1> fds{};
  fds[0].fd = client.get();
  fds[0].events = POLLOUT;
  if (poll(fds.data(), fds.size(), 2000) != 1)
    return 4;
  int err = 0;
  socklen_t errlen = sizeof err;
  if (getsockopt(client.get(), SOL_SOCKET, SO_ERROR, &err, &errlen) != 0 || err != 0)
    return 5;
  fcntl(client.get(), F_SETFL, flags);

  sockaddr_in peer{};
  socklen_t len = sizeof peer;
  // The raw accept shape stays tested here; checked code cannot close its
  // result (safe::accept returns a unique_fd and the peer address), so conn
  // stays open until exit.
  int conn = accept(server.get(), reinterpret_cast<sockaddr *>(&peer), &len);
  if (conn < 0)
    return 6;
  std::string ip(INET_ADDRSTRLEN, '\0');
  inet_ntop(AF_INET, &peer.sin_addr, ip.data(), ip.size());

  // A read that times out sets errno to EAGAIN.
  timeval tv{0, 100000};
  setsockopt(conn, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  std::vector<char> buf(16);
  errno = 0;
  ssize_t n = recv(conn, buf.data(), buf.size(), 0);
  bool timed_out = n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK);
  std::vector<pollfd> many(1);
  many[0].fd = conn;
  many[0].events = POLLIN;
  int ready = poll(many.data(), many.size(), 0);

  std::println("peer {} via getpeername {}, timed out {}, ready {}",
               peer_ip(client.get()) == "127.0.0.1" ? "ok" : "bad", peer_ip(conn),
               timed_out, ready);
  std::fflush(stdout);
  std::print(stderr, "{}\n", "done");
  std::fflush(stderr);
  return timed_out && ready == 0 ? 0 : 7;
}
