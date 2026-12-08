// expect: 'r' points into 'fd', which a later call may move or free before 'r' is used
// reset() closes the descriptor r names.
#include <sys/socket.h>
#include <safe/fd.hpp>
int main() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  const int &r = fd.get();
  fd.reset();
  return r;
}
