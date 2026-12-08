// expect: 'fds' points into 'fd', which a later call may move or free before 'fds' is used
// A pollfd_entry holds its unique_fd's number and borrows it: moving the
// unique_fd (whose new owner may close the number, and the next socket()
// reuse it) while the entry is still polled is refused.
#include <safe/fd.hpp>
#include <chrono>
#include <utility>
#include <vector>
int main() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM).value();
  std::vector<safe::pollfd_entry> fds;
  fds.push_back(safe::pollfd_entry(fd, POLLIN));
  safe::unique_fd other = std::move(fd);
  other.reset();
  auto r = safe::poll(fds, std::chrono::milliseconds(0));
  return r ? 0 : 1;
}
