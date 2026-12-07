// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// A vector of tokens outlives the string its token borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::vector<Token> v;
  {
    std::string s = "a value long enough to live on the heap";
    v.push_back(Token(s));
  }
  std::string c(v[0].text);
  std::puts(c.c_str());
}
