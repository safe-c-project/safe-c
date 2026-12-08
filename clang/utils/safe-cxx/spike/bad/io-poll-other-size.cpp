// expect: raw pointer passed to unchecked library function 'poll'
// The count is another array's: poll reads past the one it is given.
#include <poll.h>
#include <array>
int main() {
  std::array<pollfd, 1> fds{};
  std::array<pollfd, 8> more{};
  return poll(fds.data(), more.size(), 0);
}
