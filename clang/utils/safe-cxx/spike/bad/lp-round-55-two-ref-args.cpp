// expect: 'r' points into 't', which a later call may move or free before 'r' is used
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
[[clang::lifetimes(return = a)]] std::string_view pickv(const Entry &a, const Entry &b) { (void)b; return a.v; }
int main() {
  std::string owner = "key";
  std::string t = LONG;
  Entry a(owner, t), b(owner, owner);
  std::string_view r = pickv(a, b);
  t.clear();
  t.shrink_to_fit();
  use(r);
}
