// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// The iterator std::ranges::find_if returns carries the elements' borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <algorithm>
int main() {
  std::string keep = "a value long enough to live on the heap";
  Token t(keep);
  {
    std::string s = "a value long enough to live on the heap";
    std::vector<Token> v;
    v.push_back(Token(s));
    auto it = std::ranges::find_if(v, [](const Token &x) { return !x.text.empty(); });
    if (it != v.end())
      t = *it;
  }
  std::string c(t.text);
  std::puts(c.c_str());
}
