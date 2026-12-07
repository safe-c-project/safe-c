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
  auto p = std::make_unique<std::string>(L);
  std::string &a = *p;
  const char &r = p->front();
  a += L;
  a += L;
  std::printf("%c\n", r);
}
