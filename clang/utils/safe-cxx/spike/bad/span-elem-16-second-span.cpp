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
sv f(std::span<const sv> a, std::span<const sv> b) {
  return b.empty() ? a[0] : b[0];
}
int main() {
  std::vector<sv> va, vb;
  std::string keep(100, 'k');
  va.push_back(keep);
  sv r;
  {
    std::string t(100, 't');
    vb.push_back(t);
    r = f(va, vb);
  }
  return r[50];
}
