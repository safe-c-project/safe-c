// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>
int thr() { throw std::runtime_error("c"); }
struct B {
  virtual ~B() = default;
};
struct D : B {};
struct S {
  int a = 0;
  int b = thr();
};
int nd(int x = thr()) noexcept { return x; }
struct M {
  int q = 0;
  M() { throw std::runtime_error("m"); }
};
int main() {
  B bb;
  const B &rb = bb;
  std::vector<int> v{1, 2, 3};
  const int &r = v[0];
  try {
    const int &q = v[1];
    try {
      v = std::vector<int>{};
      int k = (dynamic_cast<const D &>(rb), 1);
      (void)k;
      return 0;
    } catch (const std::logic_error &) {
      return 0;
    }
    (void)q;
  } catch (...) {
    printf("%d\n", r);
  }
  return 0;
}
