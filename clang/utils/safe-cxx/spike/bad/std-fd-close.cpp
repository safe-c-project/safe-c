// expect: close() on a raw descriptor is not allowed in Safe C++; hold it in a safe::unique_fd
// The number stays in every copy after close, naming whatever reuses it.
#include <sys/socket.h>
#include <unistd.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  int copy = fd;
  close(fd);
  return copy;
}
