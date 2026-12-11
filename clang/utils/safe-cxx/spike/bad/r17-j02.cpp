// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <utility>
#include <variant>
#include <vector>
struct M {
  int q = 0;
  M() { throw std::runtime_error("c"); }
  M(int k) : q(k) {}
};
struct S {
  int a = 0;
  M m[2];
};
int main() {
  std::vector<int> v{1, 2, 3};
  const int &r = v[0];
  try {
    v = std::vector<int>{};
    S s{1};
    (void)s;
    return 0;
  } catch (...) {
    printf("%d\n", r);
  }
  return 0;
}
