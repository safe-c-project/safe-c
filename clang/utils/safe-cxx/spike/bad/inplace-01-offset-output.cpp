// expect: an argument that overlaps a mutable reference argument
// The output starts one element in: the last result lands past the end.
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v(4, 1);
  std::transform(v.begin(), v.end(), v.begin() + 1, [](int x) { return x + 1; });
  return v[0];
}
