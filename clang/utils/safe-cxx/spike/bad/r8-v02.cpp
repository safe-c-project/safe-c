// expect: two fields of a view class borrowing one argument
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
  std::string &s;
  std::string_view sv;
  X(std::string &a) : s(a), sv(a) {}
  void big() const { s.assign(300, 'x'); }
  char first() const { return sv[0]; }
};
int main() {
  std::string str(L);
  X x(str);
  x.big();
  std::printf("%c\n", x.first());
}
