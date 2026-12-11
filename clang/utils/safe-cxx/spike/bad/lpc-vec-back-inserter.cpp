// expect: an inserter into a container of views
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// std::back_inserter would add elements the checker does not see.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <algorithm>
#include <iterator>
int main() {
  std::vector<Token> v;
  {
    std::string s = "a value long enough to live on the heap";
    std::vector<Token> src;
    src.push_back(Token(s));
    std::ranges::copy(src, std::back_inserter(v));
  }
  std::string c(v[0].text);
  std::puts(c.c_str());
}
