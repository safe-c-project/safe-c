// A capture-less generator has no state of its own to lend.
#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> v(1);
  std::ranges::generate(v, [] { return std::string_view("literal text"); });
  return v[0][3];
}
