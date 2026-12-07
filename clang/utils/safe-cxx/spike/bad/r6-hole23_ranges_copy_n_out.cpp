// expect: 'r' points into 'dst', which a later call may move or free before 'r' is used
#include <algorithm>
#include <vector>
int main() {
  std::vector<std::vector<int>> dst(2, std::vector<int>(4, 1)),
      src(2, std::vector<int>(100, 2));
  int &r = dst[0][0];
  std::ranges::copy_n(src.begin(), 2, dst.begin());
  return r;
}
