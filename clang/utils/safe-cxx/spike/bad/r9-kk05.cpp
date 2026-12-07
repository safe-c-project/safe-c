// expect: 'r' points into 'h', which a later call may move or free before 'r' is used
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
struct H {
  std::vector<int> v{1};
  std::span<const int> all() const { return v; }
  const int &first() const { return v.front(); }
  void grow() {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
};
H &id(H &h LB) { return h; }
int main() {
  H h;
  H &a = id(h);
  const int &r = h.first();
  a.grow();
  std::printf("%d\n", r);
}
