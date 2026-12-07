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
int thr() { throw std::runtime_error("c"); }
struct S {
  int a = 0;
  int b = thr();
};
int main() {
  std::vector<int> v{1, 2, 3};
  const int &r = v[0];
  try {
    v = std::vector<int>{};
    for (int i = 0; i < 2; i++) {
      S s{};
      (void)s;
    }
    return 0;
  } catch (...) {
    printf("%d\n", r);
  }
  return 0;
}
