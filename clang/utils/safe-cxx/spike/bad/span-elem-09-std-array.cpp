// expect: local variable 't' does not live long enough
// A std::array of views passed to the span parameter.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view first(std::span<const std::string_view> s) {
  std::string_view e = s[0];
  return e;
}
int main() {
  std::array<std::string_view, 1> a;
  std::string_view r;
  {
    std::string t(100, 't');
    a[0] = t;
    r = first(a);
  }
  return r[50];
}
