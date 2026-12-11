// expect: local variable 'val' does not live long enough
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
// An optional of a class with two lifetime parameters: the value's source
// ends while the optional is still read.
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
};
int main() {
  std::string key = "a value long enough to live on the heap";
  std::optional<Entry> o;
  {
    std::string val = "a value long enough to live on the heap";
    o = Entry(key, val);
  }
  std::string c(o->v);
  std::puts(c.c_str());
}
