// expect: raw pointer passed to 'bind' is not allowed in Safe C++; use safe::bind with a safe::address from <safe/fd.hpp>
// bind(reinterpret_cast<sockaddr *>(&addr), sizeof addr) was once accepted.
#include <netinet/in.h>
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  return bind(fd, reinterpret_cast<sockaddr *>(&addr), sizeof addr);
}
