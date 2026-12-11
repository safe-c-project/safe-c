// expect: raw pointer passed to 'write' is not allowed in Safe C++; use safe::write from <safe/fd.hpp>
// The data(), size() shape of one buffer was once accepted; safe::write takes
// the buffer itself.
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  std::vector<char> buf(4, 'x');
  return (int)write(fd, buf.data(), buf.size());
}
