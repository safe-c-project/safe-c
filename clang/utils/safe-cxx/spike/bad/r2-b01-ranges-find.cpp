// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3};
  auto it = std::ranges::find(v, 2);
  v.clear();
  v.shrink_to_fit();
  return *it;
}
