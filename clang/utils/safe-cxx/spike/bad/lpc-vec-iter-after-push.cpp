// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// An iterator into the vector is read after push_back reallocated it.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string s = "a value long enough to live on the heap";
  std::vector<Token> v;
  v.push_back(Token(s));
  auto it = v.begin();
  for (int i = 0; i < 100; i++)
    v.push_back(Token(s));
  std::string c(it->text);
  std::puts(c.c_str());
}
