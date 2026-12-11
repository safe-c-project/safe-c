// expect: an argument that overlaps a mutable reference argument
// The iterator form with a lambda that grows the container.
#include <algorithm>
#include <vector>
int main() {
  std::vector<int> v(4, 1);
  auto f = [&v](int x) {
    v.push_back(x);
    return x + 1;
  };
  std::transform(v.begin(), v.end(), v.begin(), f);
  return v[0];
}
