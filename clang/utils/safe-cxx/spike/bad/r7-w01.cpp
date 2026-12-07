// expect: local variable 'b' does not live long enough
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
  V v(std::string_view("x"));
  {
    std::string b(L);
    v = V(b);
  }
  std::printf("%c\n", v.sv.at(0));
}
