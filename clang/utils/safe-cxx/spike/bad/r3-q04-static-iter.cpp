// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
#include <vector>
int first(const std::vector<int> &v) {
  static const std::vector<int>::const_iterator it = v.begin();
  return *it;
}
int main() {
  {
    std::vector<int> a(100, 1);
    first(a);
  }
  std::vector<int> b(100, 2);
  return first(b);
}
