// expect: local variable 't' does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#define LONG "a value long enough to live on the heap"
static void use(std::string_view s) { std::string c(s); std::puts(c.c_str()); }
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  [[clang::lifetimes(key = a, val = b)]] Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
  [[clang::lifetimes(return = key)]] std::string_view key() const { return k; }
  [[clang::lifetimes(return = val)]] std::string_view value() const { return v; }
};
[[clang::lifetimes(key = a, val = b)]] Entry make(const std::string &a, const std::string &b) { return Entry(a, b); }
std::string_view getv(const Entry &e) { return e.v; }
int main() {
  std::string owner = "key";
  Entry e(owner, owner);
  std::string_view r;
  {
    std::string t = LONG;
    e = Entry(owner, t);
    r = getv(e);
  }
  use(r);
}
