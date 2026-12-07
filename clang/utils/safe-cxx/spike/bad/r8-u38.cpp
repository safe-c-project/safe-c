// expect: declarations that disagree about [[clang::lifetimebound]]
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
struct C {
  std::string_view f(const std::string &a LB, const std::string &b) const;
};
int main() {
  C c;
  std::string a(L);
  std::string_view v;
  {
    std::string t(L);
    v = c.f(a, t);
  }
  std::printf("%c\n", v.at(0));
}
std::string_view C::f(const std::string &a, const std::string &b LB) const {
  return b;
}
