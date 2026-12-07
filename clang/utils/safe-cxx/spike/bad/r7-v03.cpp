// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
struct [[gsl::Pointer]] V {
  const std::string &s;
  V(const std::string &x) : s(x) {}
  V() : V(std::string("hello world long string past sso")) {}
  char first() const { return s.at(0); }
};
int main() {
  V v;
  std::printf("%c\n", v.first());
}
