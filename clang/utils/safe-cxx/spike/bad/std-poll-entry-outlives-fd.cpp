// expect: local variable 'fd' does not live long enough
// The unique_fd closes its descriptor at the end of the block; an entry
// made from it may not be polled after that.
#include <safe/fd.hpp>
#include <chrono>
#include <vector>
int main() {
  std::vector<safe::pollfd_entry> fds;
  {
    safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM).value();
    fds.push_back(safe::pollfd_entry(fd, POLLIN));
  }
  auto r = safe::poll(fds, std::chrono::milliseconds(0));
  return r ? 0 : 1;
}
