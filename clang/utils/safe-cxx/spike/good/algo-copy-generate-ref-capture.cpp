// A generator that captures by reference lends what it refers to, which outlives the elements.
#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
int main() {
  const std::string s(40, 'x');
  std::vector<std::string_view> v(1);
  std::ranges::generate(v, [&s] { return std::string_view(s); });
  return v[0][5];
}
