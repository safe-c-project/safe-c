// expect: raw pointer passed to 'getsockopt' is not allowed in Safe C++; use safe::socket_error (SO_ERROR) from <safe/fd.hpp>
// getsockopt(SO_ERROR, &err, &errlen) with a fresh length was once accepted.
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  int err = 0;
  socklen_t errlen = sizeof err;
  return getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &errlen);
}
