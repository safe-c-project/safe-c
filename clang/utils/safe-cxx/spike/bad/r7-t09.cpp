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
template <class T> struct [[gsl::Pointer]] Box {
  T t;
  Box(T x) : t(x) {}
};
struct [[gsl::Pointer]] W {
  std::string_view v;
  W(std::string_view x) : v(x) {}
};
int main() {
  W b{"k"};
  {
    std::string s(L);
    b = W(s);
  }
  std::printf("%c\n", b.v.at(0));
}
