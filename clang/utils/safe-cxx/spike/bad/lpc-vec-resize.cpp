// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// resize fills new elements with a token of a shorter-lived string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::vector<Token> v;
  {
    std::string s = "a value long enough to live on the heap";
    v.resize(3, Token(s));
  }
  std::string c(v[2].text);
  std::puts(c.c_str());
}
