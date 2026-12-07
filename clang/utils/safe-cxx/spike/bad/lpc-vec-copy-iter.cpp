// expect: handing an iterator or span that can write views to the library
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// std::copy into v.begin() would hide the new borrows from the vector.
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
    std::vector<Token> src;
    src.push_back(Token(s));
    std::copy(src.begin(), src.end(), v.begin());
  }
  std::string c(v[0].text);
  std::puts(c.c_str());
}
