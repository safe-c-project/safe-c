// expect: local variable 's' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// Inserting another vector's elements takes their borrows.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::vector<Token> w;
  w.push_back(Token(keep));
  {
    std::string s = "a value long enough to live on the heap";
    std::vector<Token> v;
    v.push_back(Token(s));
    w.insert(w.end(), v.begin(), v.end());
  }
  std::string c(w[1].text);
  std::puts(c.c_str());
}
