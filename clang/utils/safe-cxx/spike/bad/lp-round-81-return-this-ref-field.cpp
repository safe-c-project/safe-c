// expect: 'r' points into 'vs', which a later call may move or free before 'r' is used
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#define LONG "a value long enough to live on the heap"
static void use(std::string_view s) { std::string c(s); std::puts(c.c_str()); }
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] const std::string &k;
  [[clang::lifetime(val)]] const std::string &v;
  [[clang::lifetimes(key = a, val = b)]] Entry(const std::string &a, const std::string &b) : k(a), v(b) {}
  [[clang::lifetimes(return = this)]] std::string_view vv() const { return v; }
};
int main() {
  std::string owner = "key";
  std::vector<std::string> vs;
  vs.reserve(1);
  vs.push_back("v1");
  Entry e(owner, vs[0]);
  std::string_view r = e.vv();
  vs.push_back("x");
  use(r);
}
