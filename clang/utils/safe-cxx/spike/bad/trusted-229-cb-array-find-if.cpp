// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// std::array of vectors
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
int main() { std::array<VI, 1> v{VI(1, 7)}; const int& r = v[0][0];
  (void)std::find_if(v.begin(), v.end(), [](VI& e) { e.assign(100, 1); return false; }); return r - 7; }
