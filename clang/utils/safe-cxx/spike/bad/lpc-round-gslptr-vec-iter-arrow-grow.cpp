// expect: 'x' points into 'str', which a later call may move or free before 'x' is used
#include <algorithm>
#include <array>
#include <cstdio>
#include <deque>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
struct [[clang::lifetime_params(src)]] Token {
  [[clang::lifetime(src)]] std::string_view text;
  explicit Token(std::string_view t) : text(t) {}
};
static void use(std::string_view x) {
  std::string c(x);
  std::puts(c.c_str());
}
struct [[gsl::Pointer]] W {
  std::string &s;
  explicit W(std::string &x) : s(x) {}
  void grow() { s.append(" and much more text so the buffer must move to a new place"); }
  std::string_view view() const { return s; }
};
int main() {
  std::string keep = "a value long enough to live on the heap";
  std::string str = "a value long enough to live on the heap";
  std::vector<W> v;
  v.push_back(W(str));
  std::string_view x = str;
  v.begin()->grow();
  use(x);
}
