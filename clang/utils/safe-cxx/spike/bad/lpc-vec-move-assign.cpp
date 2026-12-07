// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// Move-assigning a vector takes its elements' borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::vector<Token> w;
  {
    std::string s = "a value long enough to live on the heap";
    std::vector<Token> v;
    v.push_back(Token(s));
    w = std::move(v);
  }
  std::string c(w[0].text);
  std::puts(c.c_str());
}
