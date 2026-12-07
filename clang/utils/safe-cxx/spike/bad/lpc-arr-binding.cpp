// expect: a structured binding of a container of views
#include <array>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// A structured binding of a std::array of tokens copies a token of a string that ends first.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  Token t(keep);
  {
    std::string s = "a value long enough to live on the heap";
    std::array<Token, 1> a{Token(s)};
    auto [x] = a;
    t = x;
  }
  std::string c(t.text);
  std::puts(c.c_str());
}
