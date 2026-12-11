// expect: raw pointer passed to 'connect' is not allowed in Safe C++; use safe::connect with a safe::address from <safe/fd.hpp>
// connect(reinterpret_cast<const sockaddr *>(&addr), sizeof addr) was once
// accepted.
#include <netinet/in.h>
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  return connect(fd, reinterpret_cast<const sockaddr *>(&addr), sizeof addr);
}
