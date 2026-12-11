// expect: temporary object does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// value_or's fallback borrows a temporary string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::optional<Token> o;
  Token t = o.value_or(Token(std::string("a value long enough to live on the heap")));
  std::string c(t.text);
  std::puts(c.c_str());
}
