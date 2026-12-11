// expect: a structured binding of a view class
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
  std::string_view sv;
  X(std::string_view a) : sv(a) {}
};
int main() {
  std::string s(L);
  X x(s);
  auto [f] = x;
  s.assign(300, 'x');
  std::printf("%c\n", f.at(0));
}
