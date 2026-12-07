// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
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
struct [[gsl::Pointer]] X {
  std::vector<int> &v;
  X(std::vector<int> &a) : v(a) {}
  std::vector<int> &get() const { return v; }
  void grow() const {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
  std::span<int> all() const { return v; }
};
int main() {
  std::vector<int> v{1};
  X x(v);
  std::vector<int> &a = x.get();
  int &r = v.front();
  for (int i = 0; i < 100; i++)
    a.push_back(i);
  std::printf("%d\n", r);
}
