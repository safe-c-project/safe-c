// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// A std::array built with a token of a shorter-lived string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <array>
int main() {
  std::string keep = "a value long enough to live on the heap";
  Token t(keep);
  {
    std::string s = "a value long enough to live on the heap";
    std::array<Token, 1> a{Token(s)};
    t = a[0];
  }
  std::string c(t.text);
  std::puts(c.c_str());
}
