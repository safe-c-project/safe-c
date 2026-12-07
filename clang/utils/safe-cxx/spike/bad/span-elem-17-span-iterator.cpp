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
sv f(std::span<const sv>::iterator it) { return *it; }
int main() {
  std::vector<sv> vs;
  sv r;
  {
    std::string t(100, 't');
    vs.push_back(t);
    std::span<const sv> s(vs);
    r = f(s.begin());
  }
  return r[50];
}
