// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// ranges::any_of projection grows the element
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
using VI = std::vector<int>;
using VV = std::vector<VI>;
int main() { VV v(1, VI(1, 7)); const int& r = v[0][0];
  (void)std::ranges::any_of(v, [](int) { return false; }, [](VI& e) { e.assign(100, 1); return 0; }); return r - 7; }
