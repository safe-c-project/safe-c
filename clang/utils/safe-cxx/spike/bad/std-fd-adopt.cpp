// expect: 'adopt' is not allowed in Safe C++
// Only the factories make a unique_fd: adopting a number another unique_fd
// owns would close it twice.
#include <sys/socket.h>
#include <safe/fd.hpp>
int main() {
  safe::unique_fd a = safe::socket(AF_INET, SOCK_STREAM, 0).value();
  safe::unique_fd b = safe::detail::fd_access::adopt(a.get());
  return b.valid();
}
