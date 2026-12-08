// expect: raw pointer passed to unchecked library function 'getsockopt'
// The kernel writes up to len bytes into a 4-byte int.
#include <sys/socket.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  int v = 0;
  socklen_t len = 64;
  return getsockopt(fd, SOL_SOCKET, SO_LINGER, &v, &len);
}
