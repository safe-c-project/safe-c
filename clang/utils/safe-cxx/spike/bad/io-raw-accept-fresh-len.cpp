// expect: raw pointer passed to 'accept' is not allowed in Safe C++; use safe::accept from <safe/fd.hpp>
// accept with a fresh socklen_t len = sizeof peer was once accepted.
#include <netinet/in.h>
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in peer{};
  socklen_t len = sizeof peer;
  return accept(fd, reinterpret_cast<sockaddr *>(&peer), &len);
}
