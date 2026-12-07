// expect: 'r' points into 'p', which a later call may move or free before 'r' is used
#include <utility>
#include <vector>
int main() {
  std::pair<std::vector<int>, int> p{{1, 2, 3}, 0};
  auto &[a, b] = p;
  int &r = a[0];
  p.first.clear();
  p.first.shrink_to_fit();
  r = 1;
  return b;
}
