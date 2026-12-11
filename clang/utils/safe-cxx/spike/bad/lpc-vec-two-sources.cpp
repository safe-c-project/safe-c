// expect: local variable 'b' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// Tokens of two strings in one vector: the vector may not outlive either.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string a = "a value long enough to live on the heap";
  std::vector<Token> v;
  {
    std::string b = "a value long enough to live on the heap";
    v.push_back(Token(a));
    v.push_back(Token(b));
  }
  std::string c(v.back().text);
  std::puts(c.c_str());
}
