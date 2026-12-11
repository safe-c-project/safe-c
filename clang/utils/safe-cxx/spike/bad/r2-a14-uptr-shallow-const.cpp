// expect: reaching a non-const object through a const std::unique_ptr
#include <memory>
#include <vector>
int f(const std::unique_ptr<std::vector<int>> &p, const int &x) {
  p->clear();
  p->shrink_to_fit();
  return x;
}
int main() {
  auto up = std::make_unique<std::vector<int>>(std::vector<int>{1, 2, 3});
  return f(up, (*up)[0]);
}
