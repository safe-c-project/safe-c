// expect: 'size' is not allowed in Safe C++; it is not on the Safe C++ library list
// A free function outside std that shares a std function's name (size) is not
// trusted by name.
#include <unvouched.h>
#include <vector>
int main() {
  std::vector<int> v(1);
  return unvouched::size(v);
}
