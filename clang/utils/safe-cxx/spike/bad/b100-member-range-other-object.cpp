// expect: an iterator range whose ends may come from different containers
#include <algorithm>
#include <vector>
struct T {
  std::vector<int> a;
  void f(T &o) { std::sort(a.begin(), o.a.end()); }
};
int main() { T t, u; t.f(u); return 0; }
