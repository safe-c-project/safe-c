// expect: a conversion operator to a reference, pointer or view
#include <span>
#include <vector>
struct W {
  std::vector<int> v{1, 2, 3};
  operator std::span<int>() { return v; }
};
int main() {
  W w;
  std::span<int> sp = w;
  w.v.clear();
  w.v.shrink_to_fit();
  return sp[0];
}
