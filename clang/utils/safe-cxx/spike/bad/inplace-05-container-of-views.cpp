// expect: local variable 'longer' does not live long enough
// In place over a container of views, the new views may borrow something
// that ends first.
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string_view> v{"a", "b"};
  {
    std::string longer(40, 'x');
    std::ranges::transform(v, v.begin(),
                           [&longer](std::string_view) { return std::string_view(longer); });
  }
  return v[0][5];
}
