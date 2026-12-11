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
  std::string::const_iterator it;
  I(const std::string &a) : it(a.begin()) {}
  char deref() const { return *it; }
};
int main() {
  std::string s(L);
  I i(s);
  s += L;
  s += L;
  std::printf("%c\n", i.deref());
}
