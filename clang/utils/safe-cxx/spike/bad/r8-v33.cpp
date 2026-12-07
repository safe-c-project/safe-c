// expect: 'r' points into 'vec', which a later call may move or free before 'r' is used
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
struct [[gsl::Pointer]] W {
  std::vector<int> &v;
  W(std::vector<int> &a) : v(a) {}
  std::vector<int> &vec() const { return v; }
  int &operator[](std::size_t i) const { return v[i]; }
  int &at(std::size_t i) const { return v.at(i); }
  int &back() const { return v.back(); }
  std::span<int> subspan(std::size_t i) const {
    return std::span<int>(v).subspan(i);
  }
  int &operator*() const { return v.front(); }
};
int main() {
  std::vector<int> vec{1, 2};
  W w(vec);
  int &r = *w;
  for (int i = 0; i < 100; i++)
    vec.push_back(i);
  std::printf("%d\n", r);
}
