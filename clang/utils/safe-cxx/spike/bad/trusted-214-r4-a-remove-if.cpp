// expect: local variable 'x' does not live long enough
// std::remove_if hands each element to a callback by non-const reference; the borrow the callback gives it is lost.
#include <algorithm>
#include <vector>
class __unsafe S {
  const int* p;
public:
  __unsafe S() : p(nullptr) {}
  __unsafe void set(const int& x) { p = &x; }
  __unsafe int get() const { return p ? *p : -1; }
};
int main() {
  std::vector<S> v(1);
  {
    int x = 1;
    (void)std::remove_if(v.begin(), v.end(), [&](S& s) { s.set(x); return false; });
  }
  return v[0].get();
}
