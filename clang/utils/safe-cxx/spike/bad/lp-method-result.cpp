// expect: local variable 'val' does not live long enough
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
// What value() hands out borrows the value's source, which ends first.
int main() {
  std::string owner = "key";
  std::string_view v;
  {
    std::string val = "a value long enough to live on the heap";
    Entry e = make(owner, val);
    v = e.value();
  }
  std::string copy(v);
  std::puts(copy.c_str());
}
