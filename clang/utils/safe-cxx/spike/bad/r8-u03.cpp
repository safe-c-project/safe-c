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
__unsafe std::string_view f(std::shared_ptr<std::string> p LB) { return *p; }
int main() {
  std::string_view v = f(std::make_shared<std::string>(L));
  std::printf("%c\n", v.at(0));
}
