// Another argument changes the buffer between data() and size().
#include <sys/socket.h>
#include <vector>
int main() {
  std::vector<char> v(4);
  return (int)recv(0, v.data(), v.size(), (v.resize(1000), 0));
}
