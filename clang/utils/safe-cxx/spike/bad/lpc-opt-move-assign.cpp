// expect: local variable 's' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// Move-assigning from another optional takes its borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::optional<Token> o;
  {
    std::string s = "a value long enough to live on the heap";
    std::optional<Token> p = Token(s);
    o = std::move(p);
  }
  std::string c(o->text);
  std::puts(c.c_str());
}
