// expect: 'i' points into 's', which a later call may move or free before 'i' is used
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
struct [[gsl::Pointer]] I {
  std::string_view sv;
  I(const std::string &a, const std::string &b, bool c) : sv(c ? a : b) {}
  char first() const { return sv.at(0); }
};
int main() {
  std::string s(L);
  std::string t(L);
  I i(s, t, true);
  s += L;
  s += L;
  std::printf("%c\n", i.first());
}
