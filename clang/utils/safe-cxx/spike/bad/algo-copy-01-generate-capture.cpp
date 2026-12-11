// expect: the call's copy of the callable does not live long enough
// ranges::generate copies the generator into its parameter; each element views the copy's string, which dies when the call returns.
#include <algorithm>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> v(1);
  std::ranges::generate(v, [s = std::string(40, 'x')] { return std::string_view(s); });
  return v[0][5];
}
