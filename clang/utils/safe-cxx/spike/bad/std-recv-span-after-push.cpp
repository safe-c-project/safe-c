// expect: 's' points into 'buf', which a later call may move or free before 's' is used
// A span into a vector does not survive a push_back that may reallocate:
// recv would write into the freed buffer.
#include <safe/fd.hpp>
#include <span>
#include <vector>
int main() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM).value();
  std::vector<char> buf(16);
  std::span<char> s(buf);
  buf.push_back('x');
  auto n = safe::recv(fd, s);
  return n ? 0 : 1;
}
