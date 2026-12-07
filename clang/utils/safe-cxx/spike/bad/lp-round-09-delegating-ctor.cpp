// expect: a delegating constructor in a class with lifetime parameters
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
  [[clang::lifetimes(key = x, val = y)]] Entry(std::string_view x, std::string_view y, int) : k(x), v(y) {}
  [[clang::lifetimes(key = a, val = b)]] Entry(std::string_view a, std::string_view b) : Entry(b, a, 0) {}
};
int main() {
  std::string owner = "key";
  std::string_view r;
  {
    std::string t = LONG;
    Entry e(owner, t);
    r = e.k;
  }
  use(r);
}
