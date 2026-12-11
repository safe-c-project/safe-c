// expect: stack memory associated with local variable 's' is returned
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// A function returns a vector of tokens of its own local string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
std::vector<Token> lex() {
  std::string s = "a value long enough to live on the heap";
  std::vector<Token> v;
  v.push_back(Token(s));
  return v;
}
int main() {
  std::vector<Token> v = lex();
  std::string c(v[0].text);
  std::puts(c.c_str());
}
