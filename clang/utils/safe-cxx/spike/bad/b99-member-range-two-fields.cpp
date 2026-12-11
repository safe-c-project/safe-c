// expect: an iterator range whose ends may come from different containers
#include <algorithm>
#include <vector>
struct T {
  std::vector<int> a, b;
  void f() { std::sort(a.begin(), b.end()); }
};
int main() { T t; t.f(); return 0; }
