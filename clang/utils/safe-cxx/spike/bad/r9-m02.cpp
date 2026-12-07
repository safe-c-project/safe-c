// expect: 'r' points into 'p', which a later call may move or free before 'r' is used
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
int main() {
  auto p = std::make_unique<std::vector<int>>(1);
  std::vector<int> &a = *p;
  int &r = p->front();
  for (int i = 0; i < 100; i++)
    a.push_back(i);
  std::printf("%d\n", r);
}
