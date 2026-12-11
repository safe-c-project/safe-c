// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <array>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// A reference to the vector does not see the borrows it gains later.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::vector<Token> v;
  const std::vector<Token> &r = v;
  {
    std::string s = "a value long enough to live on the heap";
    v.push_back(Token(s));
  }
  Token t = r[0];
  std::string c(t.text);
  std::puts(c.c_str());
}
