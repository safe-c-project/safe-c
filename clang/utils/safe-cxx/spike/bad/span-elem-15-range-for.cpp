// expect: local variable 't' does not live long enough
// An element read through a span or iterator parameter borrows what the element
// views.
#include <array>
#include <deque>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
using sv = std::string_view;
sv f(std::span<const sv> s) {
  for (sv x : s)
    return x;
  return {};
}
int main() {
  std::vector<sv> vs;
  sv r;
  {
    std::string t(100, 't');
    vs.push_back(t);
    vs.push_back(t);
    r = f(vs);
  }
  return r[50];
}
