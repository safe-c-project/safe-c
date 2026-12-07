// expect: local variable 't' does not live long enough
// The same through a const_iterator parameter.
#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>
std::string_view first(std::vector<std::string_view>::const_iterator it) {
  return *it;
}
int main() {
  std::vector<std::string_view> vs;
  std::string_view r;
  {
    std::string t(100, 't');
    vs.push_back(t);
    r = first(vs.begin());
  }
  return r[50];
}
