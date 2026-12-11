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
  N(int n) : N(std::string_view(std::to_string(n) + L)) {}
  N(std::string_view x) : sv(x) {}
  char first() const { return sv.at(0); }
};
int main() {
  N n(5);
  std::printf("%c\n", n.first());
}
