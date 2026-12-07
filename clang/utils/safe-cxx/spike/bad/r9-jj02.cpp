// expect: 'i' points into 'v', which a later call may move or free before 'i' is used
#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
#define CAT(a, b) a##b
#define LB [[CAT(cla, ng)::lifetimebound]]
struct [[gsl::Pointer]] I {
  std::span<int> sp;
  I(std::vector<int> &a) : sp(a) {}
  int first() const { return sp[0]; }
};
int main() {
  std::vector<int> v{1};
  I i(v);
  for (int k = 0; k < 100; k++)
    v.push_back(k);
  std::printf("%d\n", i.first());
}
