// expect: local variable 'w' does not live long enough
// A span of spans: the inner span read out borrows the vector it views.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::span<const int> first(std::span<const std::span<const int>> s) {
  return s[0];
}
int main() {
  std::vector<std::span<const int>> vs;
  std::span<const int> r;
  {
    std::vector<int> w(100, 1);
    vs.push_back(w);
    r = first(vs);
  }
  return r[0];
}
