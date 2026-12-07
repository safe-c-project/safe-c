// expect: raw pointer passed to unchecked library function 'setsockopt'; only a string lit
// The option length is larger than the option object.
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  char one = 1;
  long big = 0;
  return setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof big);
}
