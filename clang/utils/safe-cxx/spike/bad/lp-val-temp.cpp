// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]]
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
  [[clang::lifetimes(return = key)]] std::string_view key() const { return k; }
  [[clang::lifetimes(return = val)]] std::string_view value() const { return v; }
};
[[clang::lifetimes(key = a, val = b)]]
Entry make(const std::string &a, const std::string &b) { return Entry(a, b); }
// The value's source is a temporary that ends with the statement.
int main() {
  std::string owner = "key";
  Entry e = make(owner, std::string("a value long enough to live on the heap"));
  std::string copy(e.v);
  std::puts(copy.c_str());
}
