// expect: an algorithm writing through a plain output iterator
// The output is another, shorter container's begin().
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> in(8, 1), out(2);
  std::ranges::transform(in, out.begin(), [](int x) { return x + 1; });
  return out[0];
}
