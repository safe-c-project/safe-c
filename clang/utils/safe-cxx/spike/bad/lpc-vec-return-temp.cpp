// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// lex's result borrows its argument by elision; the argument is a temporary.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
std::vector<Token> lex(const std::string &s) {
  std::vector<Token> v;
  v.push_back(Token(s));
  return v;
}
int main() {
  std::vector<Token> v = lex(std::string("a value long enough to live on the heap"));
  std::string c(v[0].text);
  std::puts(c.c_str());
}
