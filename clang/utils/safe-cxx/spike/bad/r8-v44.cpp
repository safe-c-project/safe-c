// expect: a view class field that refers to a view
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
struct [[gsl::Pointer]] X {
  const std::string_view &r;
  X(const std::string_view &a) : r(a) {}
  char first() const { return r.at(0); }
};
int main() {
  std::string s(L);
  X x(s);
  std::printf("%c\n", x.first());
}
