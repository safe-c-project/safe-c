// expect: 'sv' points into 'v', which a later call may move or free before 'sv' is used
// An in-place transform assigns each element: a view into an element's old
// buffer dangles after it.
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string> v{std::string(40, 'a')};
  std::string_view sv = v[0];
  std::ranges::transform(v, v.begin(), [](const std::string& s) {
    return s + std::string(40, 'b');
  });
  return sv[3];
}
