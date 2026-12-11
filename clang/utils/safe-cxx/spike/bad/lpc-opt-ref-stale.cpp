// expect: 'r' points into 'o', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// A reference to the optional does not see the borrow it gains later.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::optional<Token> o;
  const std::optional<Token> &r = o;
  {
    std::string s = "a value long enough to live on the heap";
    o = Token(s);
  }
  Token t = *r;
  std::string c(t.text);
  std::puts(c.c_str());
}
