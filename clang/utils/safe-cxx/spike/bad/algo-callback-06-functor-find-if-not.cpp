// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// function object with VI& call operator
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
using VI = std::vector<int>;
using VV = std::vector<VI>;
struct G { bool operator()(VI& e) const { e.assign(100, 1); return true; } };
int main() { VV v(1, VI(1, 7)); const int& r = v[0][0];
  (void)std::find_if_not(v.begin(), v.end(), G{}); return r - 7; }
