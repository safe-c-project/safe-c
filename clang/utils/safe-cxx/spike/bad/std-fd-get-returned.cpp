// expect: stack memory associated with local variable 'fd' is returned
// The descriptor is closed when fd goes out of scope at the return.
#include <sys/socket.h>
#include <safe/fd.hpp>
const int &open_socket() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  return fd.get();
}
int main() { return open_socket(); }
