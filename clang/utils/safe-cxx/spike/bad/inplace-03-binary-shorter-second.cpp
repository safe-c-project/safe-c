// expect: an argument that overlaps a mutable reference argument
// A binary transform over its own first input still reads a second range,
// here shorter than the first.
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> a(8, 1), b(2, 1);
  std::transform(a.begin(), a.end(), b.begin(), a.begin(),
                 [](int x, int y) { return x + y; });
  return a[0];
}
