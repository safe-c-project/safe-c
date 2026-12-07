// expect: an override that borrows from other parameters than the method it overrides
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
struct B {
  __unsafe virtual std::string_view name(const std::string &a LB,
                                         const std::string &b) const = 0;
};
struct D : B {
  std::string_view name(const std::string &a,
                        const std::string &b LB) const override {
    return b;
  }
};
int main() {
  D d;
  const B &r = d;
  std::string a(L);
  std::string_view v;
  {
    std::string t(L);
    v = r.name(a, t);
  }
  std::printf("%c\n", v.at(0));
}
