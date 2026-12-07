// expect: 'o' points into 's', which a later call may move or free before 'o' is used
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// The string a std::optional<std::string_view> views grows and moves its buffer.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string s = "a value long enough to live on the heap";
  std::optional<std::string_view> o = std::string_view(s);
  s += " and then some more text so the buffer moves";
  std::string c(*o);
  std::puts(c.c_str());
}
