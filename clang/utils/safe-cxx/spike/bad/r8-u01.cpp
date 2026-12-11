// expect: [[clang::lifetimebound]] on a parameter passed by value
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
__unsafe std::string_view f(std::string s LB) {
  return std::string_view(s).substr(0, 5);
}
int main() {
  std::string a(L);
  std::string_view v = f(a);
  std::printf("%c\n", v.at(0));
}
