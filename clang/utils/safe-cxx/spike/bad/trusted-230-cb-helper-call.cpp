// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// predicate passes the element to a helper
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
static void helper(VI& e) { e.assign(100, 1); }
int main() { VV v(1, VI(1, 7)); const int& r = v[0][0];
  (void)std::all_of(v.begin(), v.end(), [](VI& e) { helper(e); return true; }); return r - 7; }
