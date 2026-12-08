// expect: raw pointer passed to 'poll' is not allowed in Safe C++; use safe::poll with safe::pollfd_entry from <safe/fd.hpp>
// poll(fds.data(), fds.size(), ms) over pollfd records was once accepted.
#include <poll.h>
#include <sys/socket.h>
#include <vector>
int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  std::vector<pollfd> fds(1);
  fds[0].fd = fd;
  fds[0].events = POLLIN;
  return poll(fds.data(), fds.size(), 0);
}
