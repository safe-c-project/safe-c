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
  [[clang::lifetimes(return = this)]] std::string_view vv() const { return v; }
};
int main() {
  std::string owner = "key";
  std::string t = LONG;
  Entry e(owner, t);
  std::string_view r = e.vv();
  t.clear();
  t.shrink_to_fit();
  use(r);
}
