// expect: raw pointer passed to 'recv' is not allowed in Safe C++
// recv's length is larger than the buffer it writes: only v.size() is trusted.
#include <sys/socket.h>
#include <vector>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  std::vector<char> v(8);
  return (int)recv(fd, v.data(), v.size() + 8, 0);
}
