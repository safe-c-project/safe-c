// expect: 'fd' is used after it was moved from; assign it a new value first
// After the move fd is empty (and the new owner may close the number): the
// wrappers take the unique_fd, so a use after the move is the move rule's.
#include <safe/fd.hpp>
#include <utility>
int main() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM).value();
  safe::unique_fd other = std::move(fd);
  auto n = safe::send(fd, "x");
  return n ? 0 : 1;
}
