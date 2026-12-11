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
struct E : B {};
int main() {
  std::vector<int> v{1, 2, 3};
  const int &r = v[0];
  try {
    v = std::vector<int>{};
    E e;
    const B &rb = e;
    const D &d = dynamic_cast<const D &>(rb);
    (void)d;
    return 0;
  } catch (...) {
    printf("%d\n", r);
  }
  return 0;
}
