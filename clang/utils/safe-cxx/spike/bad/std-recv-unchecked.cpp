// expect: dereferencing 'n', which may hold an error here is not allowed in Safe C++
// recv returns how many bytes came, or the error: a closed or nonblocking
// socket gives the error, so check it before reading the count.
#include <safe/fd.hpp>
#include <vector>
int main() {
  safe::unique_fd fd = safe::socket(AF_INET, SOCK_STREAM).value();
  std::vector<char> buf(16);
  auto n = safe::recv(fd, buf);
  return static_cast<int>(*n);
}
