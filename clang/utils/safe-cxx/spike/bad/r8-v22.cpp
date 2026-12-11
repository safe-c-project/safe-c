// expect: 'it' points into 'vec', which a later call may move or free before 'it' is used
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
  auto begin() const { return v.begin(); }
  auto end() const { return v.end(); }
  int &front() const { return v.front(); }
  std::span<int> all() const { return v; }
  void grow() const {
    for (int i = 0; i < 100; i++)
      v.push_back(i);
  }
};
int main() {
  std::vector<int> vec{1, 2};
  W w(vec);
  auto it = w.begin();
  vec.push_back(3);
  for (int i = 0; i < 100; i++)
    vec.push_back(i);
  std::printf("%d\n", *it);
}
