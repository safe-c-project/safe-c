// expect: local variable 't' does not live long enough
// A function template over the element type.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
template <class T> T first(std::span<const T> s) { return s[0]; }
int main() {
  std::vector<std::string_view> vs;
  std::string_view r;
  {
    std::string t(100, 't');
    vs.push_back(t);
    r = first<std::string_view>(vs);
  }
  return r[50];
}
