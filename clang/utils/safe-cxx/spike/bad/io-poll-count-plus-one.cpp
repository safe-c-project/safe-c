// expect: raw pointer passed to unchecked library function 'poll'
// One pollfd more than the vector holds.
#include <poll.h>
#include <vector>
int main() {
  std::vector<pollfd> fds(1);
  return poll(fds.data(), fds.size() + 1, 0);
}
