// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// A span of the vector carries the elements' borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <span>
int main() {
  std::string keep = "a value long enough to live on the heap";
  Token t(keep);
  {
    std::string s = "a value long enough to live on the heap";
    std::vector<Token> v;
    v.push_back(Token(s));
    std::span<const Token> sp = v;
    t = sp[0];
  }
  std::string c(t.text);
  std::puts(c.c_str());
}
