// Sean Baxter's example: std::sort takes two iterators and
// can't tell that they come from different vectors.
// Plain C++ compiles this; sort then walks off the end of v1.
#include <algorithm>
#include <vector>

int main() {
  std::vector<int> v1 = {3, 1, 2};
  std::vector<int> v2 = {6, 5, 4};
  std::sort(v1.begin(), v2.end());
  return v1[0];
}
