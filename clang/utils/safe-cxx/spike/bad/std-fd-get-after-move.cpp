// expect: 'r' points into 'fd', which a later call may move or free before 'r' is used
// get() borrows the unique_fd: the move empties it (and the new owner may
// close the number) while r still names it.
#include <sys/socket.h>
#include <safe/fd.hpp>
#include <utility>
int main() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  const int &r = fd.get();
  safe::unique_fd other = std::move(fd);
  return r;
}
