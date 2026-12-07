// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// auto&& generic lambda
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
using VI = std::vector<int>;
using VV = std::vector<VI>;
int main() { VV v(1, VI(1, 7)); const int& r = v[0][0];
  (void)std::all_of(v.begin(), v.end(), [](auto&& e) { e.assign(100, 1); return true; }); return r - 7; }
