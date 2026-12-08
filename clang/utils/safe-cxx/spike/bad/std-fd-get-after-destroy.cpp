// expect: 'r' points into 'o', which a later call may move or free before 'r' is used
// The unique_fd in o is destroyed, and its descriptor closed, while r names it.
#include <fcntl.h>
#include <safe/fd.hpp>
#include <optional>
#include <utility>
int main() {
  std::optional<safe::unique_fd> o;
  o.emplace(safe::open("/dev/null", O_RDONLY).value());
  const int &r = o->get();
  o.reset();
  return r;
}
