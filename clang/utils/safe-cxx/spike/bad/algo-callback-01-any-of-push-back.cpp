// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
// Same cause with no trusted class: std::vector<std::vector<int>>.
#include <algorithm>
#include <vector>
int main() {
  std::vector<std::vector<int>> v(1, std::vector<int>(1, 7));
  const int& r = v[0][0];
  (void)std::any_of(v.begin(), v.end(), [](std::vector<int>& e) { e.push_back(1); return false; });
  return r - 7;
}
