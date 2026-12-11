// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// std::find_if_not with a callback that mutates the element: borrows into the element are not ended.
#include <algorithm>
#include <vector>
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
int main() {
  std::vector<Box> v(1);
  const int& r = v[0].get();
  (void)std::find_if_not(v.begin(), v.end(), [](Box& b) { b.renew(); return true; });
  return r - 7;
}
