// expect: temporary object does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// A std::optional<std::string_view> built from a temporary string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::optional<std::string_view> o = std::string("a value long enough to live on the heap");
  std::string c(*o);
  std::puts(c.c_str());
}
