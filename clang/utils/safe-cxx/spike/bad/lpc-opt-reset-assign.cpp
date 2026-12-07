// expect: local variable 's' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// After reset, the optional is given a token that borrows a shorter-lived string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::optional<Token> o = Token(keep);
  o.reset();
  {
    std::string s = "a value long enough to live on the heap";
    o = Token(s);
  }
  std::string c(o->text);
  std::puts(c.c_str());
}
