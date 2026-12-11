// expect: reaching a non-const object through a const std::unique_ptr
#include <algorithm>
#include <memory>
#include <vector>
int main() {
  auto up = std::make_unique<std::vector<int>>(4, 1);
  const auto &cp = up;
  auto &vec = *up;
  int s = 0;
  std::for_each(vec.begin(), vec.end(), [&cp, &s](int x) {
    cp->push_back(x);
    s += x;
  });
  return s;
}
