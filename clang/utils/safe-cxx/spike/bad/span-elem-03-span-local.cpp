// expect: local variable 't' does not live long enough
// The same with a span variable passed in.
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
    std::span<const std::string_view> sp(vs);
    r = first(sp);
  }
  return r[50];
}
