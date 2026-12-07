// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// A deque of tokens outlives the string its token borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <deque>
int main() {
  std::deque<Token> d;
  {
    std::string s = "a value long enough to live on the heap";
    d.push_front(Token(s));
  }
  std::string c(d.front().text);
  std::puts(c.c_str());
}
