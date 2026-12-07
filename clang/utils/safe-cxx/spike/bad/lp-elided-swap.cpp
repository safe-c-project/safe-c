// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
struct [[clang::lifetime_params(key, val)]] Entry {
  [[clang::lifetime(key)]] std::string_view k;
  [[clang::lifetime(val)]] std::string_view v;
  Entry(std::string_view a, std::string_view b) : k(a), v(b) {}
};
// No contract: each lifetime parameter of the result may borrow from either
// argument, as this body does.
Entry make(const std::string &a, const std::string &b) { return Entry(b, a); }
int main() {
  std::string owner = "key";
  Entry e = make(owner, std::string("a value long enough to live on the heap"));
  std::string copy(e.k);
  std::puts(copy.c_str());
}
