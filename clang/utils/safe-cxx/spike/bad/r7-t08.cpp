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
  V v;
  W(V x) : v(x) {}
};
int main() {
  W b{V("k")};
  {
    std::string s(L);
    b = W(V(s));
  }
  std::printf("%c\n", b.v.first());
}
