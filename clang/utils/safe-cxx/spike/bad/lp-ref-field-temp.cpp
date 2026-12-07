// expect: temporary object does not live long enough
#include <cstdio>
#include <string>
#include <string_view>
// A reference field read from outside refers to what its lifetime parameter
// borrows: here a temporary.
struct [[clang::lifetime_params(a, b)]] Pair {
  [[clang::lifetime(a)]] std::string_view first;
  [[clang::lifetime(b)]] const std::string &second;
  Pair(std::string_view x, const std::string &y) : first(x), second(y) {}
};
int main() {
  std::string owner = "key";
  Pair p(owner, std::string("a value long enough to live on the heap"));
  std::string copy(p.second);
  std::puts(copy.c_str());
}
