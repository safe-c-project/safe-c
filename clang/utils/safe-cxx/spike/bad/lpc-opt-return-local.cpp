// expect: stack memory associated with local variable 's' is returned
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// A function returns an optional token that borrows its own local string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
std::optional<Token> make() {
  std::string s = "a value long enough to live on the heap";
  return Token(s);
}
int main() {
  std::optional<Token> o = make();
  std::string c(o->text);
  std::puts(c.c_str());
}
