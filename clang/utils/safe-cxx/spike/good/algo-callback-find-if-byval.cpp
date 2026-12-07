// by-value generic predicate
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
using VI = std::vector<int>;
using VV = std::vector<VI>;
int main() { VV v(1, VI(1, 7)); const int& r = v[0][0];
  (void)std::find_if(v.begin(), v.end(), [](auto e) { return e.empty(); }); return r - 7; }
