// expect: raw pointer passed to 'getsockname' is not allowed in Safe C++; use safe::local_address from <safe/fd.hpp>
// getsockname with a fresh socklen_t len = sizeof self was once accepted.
#include <netinet/in.h>
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in self{};
  socklen_t len = sizeof self;
  return getsockname(fd, reinterpret_cast<sockaddr *>(&self), &len);
}
