// expect: an argument that overlaps a mutable reference argument
// A named lambda may change what it captures: growing the container being
// transformed frees the storage the transform reads and writes.
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v(4, 1);
  auto f = [&v](int x) {
    v.push_back(x);
    return x + 1;
  };
  std::ranges::transform(v, v.begin(), f);
  return v[0];
}
