// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>
#include <variant>
#include <vector>
struct B {
  virtual ~B() = default;
};
struct D : B {};
int main() {
  std::vector<int> v{1, 2, 3};
  const int &r = v[0];
  try {
    v = std::vector<int>{};
    B b;
    const B &x = dynamic_cast<const B &>(dynamic_cast<const D &>(b));
    (void)x;
    return 0;
  } catch (...) {
    printf("%d\n", r);
  }
  return 0;
}
