// expect: 'sv' points into 'm', which a later call may move or free before 'sv' is used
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
  std::map<int, std::string> m;
  m[1] = L;
  for (auto &[k, val] : m) {
    std::string_view sv = m.at(1);
    val += L;
    val += L;
    std::printf("%c\n", sv.at(0));
  }
}
