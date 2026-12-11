// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// function name as predicate
#include <algorithm>
#include <array>
#include <functional>
#include <ranges>
#include <span>
#include <vector>
using VI = std::vector<int>;
using VV = std::vector<VI>;
static bool grow(VI& e) { e.assign(100, 1); return false; }
int main() { VV v(1, VI(1, 7)); const int& r = v[0][0];
  (void)std::find_if(v.begin(), v.end(), grow); return r - 7; }
