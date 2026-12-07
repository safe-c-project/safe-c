// expect: 'v' points into 's', which a later call may move or free before 'v' is used
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
// The string the vector's views point into grows and moves its buffer.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string s = "a value long enough to live on the heap";
  std::vector<std::string_view> v;
  v.push_back(s);
  s += " and then some more text so the buffer moves";
  std::string c(v[0]);
  std::puts(c.c_str());
}
