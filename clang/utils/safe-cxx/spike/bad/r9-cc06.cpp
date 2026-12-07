// expect: 'r' points into 'm', which a later call may move or free before 'r' is used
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
  std::map<int, std::vector<int>> m;
  m[1] = {1};
  for (auto &[k, val] : m) {
    int &r = m.at(1).front();
    for (int i = 0; i < 100; i++)
      val.push_back(i);
    std::printf("%d\n", r);
  }
}
