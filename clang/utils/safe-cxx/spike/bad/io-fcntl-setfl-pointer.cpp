// expect: fcntl other than fcntl(fd, F_GETFL) and fcntl(fd, F_SETFL, flags) is not allowed
// F_SETFL with a pointer where the flags go.
#include <fcntl.h>
#include <string>
int main() {
  std::string s = "x";
  return fcntl(0, F_SETFL, s.c_str());
}
