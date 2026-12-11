// expect: temporary object does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// The contract ties the result to a; the caller's a is a temporary.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
[[clang::lifetimes(return = a)]]
std::optional<Token> first(const std::string &a, const std::string &b) {
  if (b.empty())
    return std::nullopt;
  return Token(a);
}
int main() {
  std::string b = "b";
  std::optional<Token> o = first(std::string("a value long enough to live on the heap"), b);
  std::string c(o->text);
  std::puts(c.c_str());
}
