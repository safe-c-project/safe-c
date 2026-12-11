// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
// One lifetime parameter: the token's text borrows a temporary.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  Token t(std::string("a value long enough to live on the heap"));
  std::string copy(t.text);
  std::puts(copy.c_str());
}
