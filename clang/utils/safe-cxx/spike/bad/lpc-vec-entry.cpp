// expect: local variable 'val' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
};
// A vector of a class with two lifetime parameters: the value's source ends first.
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
int main() {
  std::string key = "a value long enough to live on the heap";
  std::vector<Entry> v;
  {
    std::string val = "a value long enough to live on the heap";
    v.push_back(Entry(key, val));
  }
  std::string c(v[0].v);
  std::puts(c.c_str());
}
