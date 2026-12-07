// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
#include <span>
#include <vector>
int first(std::span<const int> in) {
  static const std::span<const int> s = in;
  return s[0];
}
int main() {
  {
    std::vector<int> a(100, 1);
    first(a);
  }
  std::vector<int> b(100, 2);
  return first(b);
}
