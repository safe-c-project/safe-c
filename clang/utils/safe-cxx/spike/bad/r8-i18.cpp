// expect: 'it' points into 'str', which a later call may move or free before 'it' is used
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
struct [[gsl::Pointer]] W {
  std::string &s;
  W(std::string &a) : s(a) {}
  auto begin() const { return s.begin(); }
};
int main() {
  std::string str(L);
  W w(str);
  auto it = w.begin();
  str.assign(300, 'x');
  std::printf("%c\n", *it);
}
