// expect: raw pointer passed to 'setsockopt' is not allowed in Safe C++; use safe::set_reuse_address or safe::set_timeout from <safe/fd.hpp>
// setsockopt(&one, sizeof one) was once accepted.
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  int one = 1;
  return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
}
