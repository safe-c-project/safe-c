// The buffer is resized after data() is taken: p points at freed memory.
#include <unistd.h>
#include <vector>
int main() {
  std::vector<char> v(4);
  char *p = v.data();
  v.resize(1000);
  return (int)read(0, p, v.size());
}
