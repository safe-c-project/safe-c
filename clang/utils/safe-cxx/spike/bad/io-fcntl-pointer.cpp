// expect: fcntl other than fcntl(fd, F_GETFL) and fcntl(fd, F_SETFL, flags) is not allowed
// F_GETLK writes a struct flock through a pointer the kernel trusts.
#include <fcntl.h>
int main() {
  struct flock fl{};
  return fcntl(0, F_GETLK, &fl);
}
