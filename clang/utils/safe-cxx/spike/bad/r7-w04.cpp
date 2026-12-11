// expect: local variable 's' does not live long enough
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
int main() {
  std::string_view x;
  {
    std::string s(L);
    V v(s);
    x = v.sv;
  }
  std::printf("%c\n", x.at(0));
}
