// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// The contract ties the result to a; the caller's a is a temporary.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
[[clang::lifetimes(return = a)]]
std::vector<Token> lex(const std::string &a, const std::string &b) {
  std::vector<Token> v;
  if (!b.empty())
    v.push_back(Token(a));
  return v;
}
int main() {
  std::string b = "b";
  std::vector<Token> v = lex(std::string("a value long enough to live on the heap"), b);
  std::string c(v[0].text);
  std::puts(c.c_str());
}
