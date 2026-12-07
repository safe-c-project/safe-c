// expect: 'k' points into 'v', which a later call may move or free before 'k' is used
#include <vector>
int main() {
  std::vector<int> v(100, 1);
  auto it = v.begin();
  auto k = 3 + it;
  v.assign(1000, 2);
  return *k;
}
