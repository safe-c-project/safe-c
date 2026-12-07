// expect: stack memory associated with local variable 'local' is returned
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
// The entry returned borrows a local of the function for its value.
Entry pick(const std::string &key) {
  std::string local = "a value long enough to live on the heap";
  return make(key, local);
}
int main() {
  std::string owner = "key";
  Entry e = pick(owner);
  std::string copy(e.v);
  std::puts(copy.c_str());
}
