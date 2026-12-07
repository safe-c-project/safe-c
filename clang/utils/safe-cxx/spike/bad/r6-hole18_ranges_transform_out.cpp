// expect: 'r' points into 'dst', which a later call may move or free before 'r' is used
#include <algorithm>
#include <vector>
using VV = std::vector<std::vector<int>>;
int main() {
  VV dst(2, std::vector<int>(4, 1)), src(2, std::vector<int>(100, 2));
  int &r = dst[0][0];
  std::ranges::transform(src, dst.begin(),
                         [](const std::vector<int> &x) { return x; });
  return r;
}
