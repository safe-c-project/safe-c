// expect: local variable 't' does not live long enough
// An element read through a span parameter borrows what the element views, not
// only the vector.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view first(std::span<const std::string_view> s) { return s[0]; }
int main() {
  std::vector<std::string_view> vs;
  std::string_view r;
  {
    std::string t(100, 't');
    vs.push_back(t);
    r = first(vs);
  }
  return r[50];
}
