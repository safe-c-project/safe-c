// expect: a non-const reference to a reference, pointer, view or iterator
#include <tuple>
#include <vector>
int main() {
  std::vector<int> v{1, 2, 3}, w{4};
  auto &&[a, b] = std::forward_as_tuple(v[0], w[0]);
  v.clear();
  v.shrink_to_fit();
  a = 1;
  return b;
}
