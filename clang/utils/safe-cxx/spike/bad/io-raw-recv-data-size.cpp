// expect: raw pointer passed to 'recv' is not allowed in Safe C++; use safe::recv from <safe/fd.hpp>
// The data(), size() shape of one buffer was once accepted; safe::recv takes
// the buffer itself.
#include <sys/socket.h>
#include <vector>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  std::vector<char> buf(16);
  return (int)recv(fd, buf.data(), buf.size(), 0);
}
