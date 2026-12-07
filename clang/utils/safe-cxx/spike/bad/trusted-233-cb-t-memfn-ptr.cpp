// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// trusted: member pointer via ranges::for_each
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
class __unsafe S {
  const int* p;
public:
  __unsafe S() : p(nullptr) {}
  __unsafe void set(const int& x) { p = &x; }
  __unsafe int get() const { return p ? *p : -1; }
};
using VI = std::vector<int>;
using VV = std::vector<VI>;
class __unsafe Box {
  int* d;
public:
  __unsafe Box() : d(new int(7)) {}
  __unsafe Box(const Box& o) : d(new int(*o.d)) {}
  __unsafe Box& operator=(const Box& o) { *d = *o.d; return *this; }
  __unsafe Box(Box&& o) : Box(o) {}
  __unsafe Box& operator=(Box&& o) { return *this = o; }
  __unsafe ~Box() { delete d; }
  __unsafe void renew() { int* n = new int(*d); delete d; d = n; }
  __unsafe const int& get() const { return *d; }
};
int main() { std::vector<Box> v(1); const int& r = v[0].get();
  std::ranges::for_each(v.begin(), v.end(), &Box::renew); return r - 7; }
