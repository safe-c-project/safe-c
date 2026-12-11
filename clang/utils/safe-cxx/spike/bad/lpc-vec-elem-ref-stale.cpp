// expect: 'e' points into 'v', which a later call may move or free before 'e' is used
#include <array>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// A reference to an element does not see the element replaced through v[0].
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::vector<Token> v;
  v.push_back(Token(keep));
  const Token &e = v[0];
  {
    std::string s = "a value long enough to live on the heap";
    v[0] = Token(s);
  }
  Token t = e;
  std::string c(t.text);
  std::puts(c.c_str());
}
