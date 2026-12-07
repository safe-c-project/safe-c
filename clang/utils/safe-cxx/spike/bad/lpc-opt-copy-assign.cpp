// expect: local variable 's' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// Copy-assigning from another optional takes its borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::optional<Token> o = Token(keep);
  {
    std::string s = "a value long enough to live on the heap";
    const std::optional<Token> p = Token(s);
    o = p;
  }
  std::string c(o->text);
  std::puts(c.c_str());
}
