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
struct [[gsl::Pointer]] Y {
  std::string_view sv;
  Y(std::string_view a) : sv(a) {}
  char first() const { return sv.at(0); }
};
struct [[gsl::Pointer]] X {
  const Y &y;
  X(const Y &a) : y(a) {}
  char first() const { return y.first(); }
};
int main() {
  std::string s(L);
  X x(Y{s});
  std::printf("%c\n", x.first());
}
