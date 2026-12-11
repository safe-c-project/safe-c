// expect: temporary object does not live long enough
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
struct [[gsl::Pointer]] N {
  std::string_view sv;
  N(const std::string &a, int) : sv(a) {}
  N() : N(std::string(L), 0) {}
  char first() const { return sv.at(0); }
};
N mk() { return N(); }
int main() {
  N n = mk();
  std::printf("%c\n", n.first());
}
