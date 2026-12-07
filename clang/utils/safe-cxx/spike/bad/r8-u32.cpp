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
  virtual std::string_view get(const std::string &a LB) const { return a; }
};
struct D : B {
  std::string s{L};
  std::string_view get(const std::string &a) const LB override { return s; }
};
int main() {
  std::string a(L);
  std::string_view v;
  {
    D d;
    const B &r = d;
    v = r.get(a);
  }
  std::printf("%c\n", v.at(0));
}
