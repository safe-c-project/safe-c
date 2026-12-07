// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// std::ranges::fill writes a shorter-lived token into every element.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <algorithm>
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::vector<Token> v;
  v.push_back(Token(keep));
  {
    std::string s = "a value long enough to live on the heap";
    std::ranges::fill(v, Token(s));
  }
  std::string c(v[0].text);
  std::puts(c.c_str());
}
