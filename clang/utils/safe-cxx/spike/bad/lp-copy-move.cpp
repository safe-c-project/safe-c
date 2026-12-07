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
// A copy and then a move of the entry still borrow the temporary.
int main() {
  std::string owner = "key";
  Entry e = make(owner, std::string("a value long enough to live on the heap"));
  Entry c = e;
  Entry m = static_cast<Entry &&>(c);
  std::string copy(m.v);
  std::puts(copy.c_str());
}
