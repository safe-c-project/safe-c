// expect: a base class of a view class
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>
#define L "hello world long string past sso buffer"
struct [[gsl::Pointer]] V {
  std::string_view sv;
  V(std::string_view x) : sv(x) {}
  char first() const { return sv.at(0); }
};
struct [[gsl::Pointer]] D : V {
  D() : V(std::string(L)) {}
};
int main() {
  D d;
  std::printf("%c\n", d.first());
}
