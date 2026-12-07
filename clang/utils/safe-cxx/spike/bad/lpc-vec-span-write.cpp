// expect: handing an iterator or span that can write views to the library
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// Writing a token through a span would hide the new borrow from the vector.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
#include <algorithm>
#include <span>
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::vector<Token> v;
  v.push_back(Token(keep));
  {
    std::string s = "a value long enough to live on the heap";
    std::span<Token> sp = v;
    std::ranges::fill(sp, Token(s));
  }
  std::string c(v[0].text);
  std::puts(c.c_str());
}
