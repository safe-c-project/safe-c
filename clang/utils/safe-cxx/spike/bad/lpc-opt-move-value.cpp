// expect: local variable 's' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// Moving the element out with std::move(o).value() keeps its borrow.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  Token t(keep);
  {
    std::string s = "a value long enough to live on the heap";
    std::optional<Token> o = Token(s);
    t = std::move(o).value();
  }
  std::string c(t.text);
  std::puts(c.c_str());
}
