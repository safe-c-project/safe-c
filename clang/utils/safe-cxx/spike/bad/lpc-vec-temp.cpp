// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// A std::vector<std::string_view> keeps a view of a temporary string.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::vector<std::string_view> v;
  v.push_back(std::string("a value long enough to live on the heap"));
  std::string c(v.front());
  std::puts(c.c_str());
}
