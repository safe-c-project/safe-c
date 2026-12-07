// expect: local variable 's' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
// A function given the optional by const reference returns its element: the
// result borrows what the element borrows, which ends before it is read.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
Token get(const std::optional<Token> &o) { return *o; }
int main() {
  std::string keep = "kept";
  Token t(keep);
  {
    std::string s = "a value long enough to live on the heap";
    std::optional<Token> o = Token(s);
    t = get(o);
  }
  std::string c(t.text);
  std::puts(c.c_str());
}
