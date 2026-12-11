// expect: assigning a view through a reference
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// Writing a token through an iterator would hide the new borrow from the vector.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::vector<Token> v;
  v.push_back(Token(keep));
  {
    std::string s = "a value long enough to live on the heap";
    auto it = v.begin();
    *it = Token(s);
  }
  std::string c(v[0].text);
  std::puts(c.c_str());
}
