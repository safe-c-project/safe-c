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
  std::string_view out("k");
  {
    std::string t(L);
    X x(t);
    auto [f] = x;
    out = f;
  }
  std::printf("%c\n", out.at(0));
}
