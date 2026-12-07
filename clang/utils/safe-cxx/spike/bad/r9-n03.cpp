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
std::vector<int> &id(std::vector<int> &x LB) { return x; }
int main() {
  std::vector<int> v{1};
  std::vector<int> &a = id(v);
  auto it = v.begin();
  for (int i = 0; i < 100; i++)
    a.push_back(i);
  std::printf("%d\n", *it);
}
