// expect: changing what a view class borrows
#include <cstdio>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#ifndef __SAFE_CXX__
#define __unsafe
#endif
#define L "hello world long string past sso buffer"
struct [[gsl::Pointer]] V {
  std::string_view sv;
  V(std::string_view x) : sv(x) {}
  V(const std::string &x, int) : sv(x) {}
  char first() const { return sv.at(0); }
  void rebind(std::string_view o) { sv = o; }
  std::string_view get() const { return sv; }
};
int main() {
  std::string a(L);
  V v(a);
  {
    std::string b(L);
    v.rebind(b);
  }
  std::printf("%c\n", v.first());
}
