// expect: a view class field that refers to a view
#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
#define CAT(a, b) a##b
#define LB [[CAT(cla, ng)::lifetimebound]]
struct [[gsl::Pointer]] X {
  const std::span<const int> &r;
  X(const std::span<const int> &a) : r(a) {}
  int first() const { return r[0]; }
};
int main() {
  std::vector<int> v{1, 2};
  X x(v);
  std::printf("%d\n", x.first());
}
