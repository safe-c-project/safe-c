// expect: local variable 's' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// emplace builds the token inside the optional from a view of a shorter-lived string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::optional<Token> o;
  {
    std::string s = "a value long enough to live on the heap";
    o.emplace(std::string_view(s));
  }
  std::string c(o.value().text);
  std::puts(c.c_str());
}
