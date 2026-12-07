// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// Assigning a std::array takes the other's borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <array>
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::array<Token, 1> a{Token(keep)};
  {
    std::string s = "a value long enough to live on the heap";
    std::array<Token, 1> b{Token(s)};
    a = b;
  }
  std::string c(a[0].text);
  std::puts(c.c_str());
}
