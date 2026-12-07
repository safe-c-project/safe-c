// expect: local variable 't' does not live long enough
// The element returned in an optional.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::optional<std::string_view> first(std::span<const std::string_view> s) {
  if (s.empty())
    return std::nullopt;
  return s[0];
}
int main() {
  std::vector<std::string_view> vs;
  std::optional<std::string_view> r;
  {
    std::string t(100, 't');
    vs.push_back(t);
    r = first(vs);
  }
  return r ? (*r)[50] : 0;
}
