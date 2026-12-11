#include <cstddef>
#include <string>
#include <string_view>
// Without a contract each lifetime parameter of the result borrows from every
// argument, so the result is usable while all of them live.
struct [[clang::lifetime_params(a, b)]] Pair {
  [[clang::lifetime(a)]] std::string_view first;
  [[clang::lifetime(b)]] const std::string &second;
  Pair(std::string_view x, const std::string &y) : first(x), second(y) {}
  std::size_t total() const { return first.size() + second.size(); }
};
Pair both(const std::string &x, const std::string &y) { return Pair(x, y); }
// A method's result borrows what the object borrows.
struct [[clang::lifetime_params(a, b)]] Holder {
  [[clang::lifetime(a)]] std::string_view x;
  [[clang::lifetime(b)]] std::string_view y;
  Holder(std::string_view p, std::string_view q) : x(p), y(q) {}
  std::string_view longer() const { return x.size() > y.size() ? x : y; }
};
int main() {
  std::string a = "one", b = "three";
  Pair p = both(a, b);
  Holder h(a, b);
  std::string_view l = h.longer();
  return p.total() == 8 && p.second == "three" && l == "three" ? 0 : 1;
}
