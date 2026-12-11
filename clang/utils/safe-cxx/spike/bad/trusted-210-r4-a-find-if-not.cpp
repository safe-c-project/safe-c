// expect: local variable 'x' does not live long enough
// std::find_if_not hands each element to a callback by non-const reference; the borrow the callback gives it is lost.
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
    (void)std::find_if_not(v.begin(), v.end(), [&](S& s) { s.set(x); return true; });
  }
  return v[0].get();
}
