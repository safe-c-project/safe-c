// expect: raw pointer passed to 'setsockopt' is not allowed in Safe C++
// The option length is larger than the option object.
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  char one = 1;
  long big = 0;
  return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof big);
}
