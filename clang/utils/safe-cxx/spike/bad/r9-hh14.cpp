// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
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
struct [[gsl::Pointer]] W {
  std::vector<int> &v;
  W(std::vector<int> &a) : v(a) {}
  const W &self() const { return *this; }
  W copy() const { return *this; }
  std::span<int> all() const { return v; }
  void grow() const {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
  std::vector<int> &get() const { return v; }
};
int main() {
  std::vector<int> v{1};
  W w(v);
  W c = w.copy();
  auto it = v.begin();
  c.grow();
  std::printf("%d\n", *it);
}
