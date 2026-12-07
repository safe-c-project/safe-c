// expect: local variable 'x' does not live long enough
// Same cause with plain assignment of a trusted view, no setter.
#include <algorithm>
#include <vector>
class __unsafe V {
  const int* p;
public:
  __unsafe explicit V(const int& x) : p(&x) {}
  __unsafe int get() const { return *p; }
};
int main() {
  int z = 0;
  std::vector<V> v;
  v.push_back(V(z));
  { int x = 1; std::for_each(v.begin(), v.end(), [&](V& e) { e = V(x); }); }
  return v[0].get();
}
