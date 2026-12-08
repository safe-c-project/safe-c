// expect: raw pointer passed to unchecked library function 'setsockopt'
// The length is not the timeval's.
#include <sys/socket.h>
#include <sys/time.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  timeval tv{1, 0};
  char big[64] = {};
  return setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof big);
}
