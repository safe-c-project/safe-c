// expect: raw pointer passed to 'read' is not allowed in Safe C++; use safe::read from <safe/fd.hpp>
// The data(), size() shape of one buffer was once accepted; safe::read takes
// the buffer itself.
#include <string>
#include <sys/socket.h>
#include <unistd.h>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  std::string back(4, '\0');
  return (int)read(fd, back.data(), back.size());
}
