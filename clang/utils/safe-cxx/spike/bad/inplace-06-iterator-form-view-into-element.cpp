// expect: 'sv' points into 'v', which a later call may move or free before 'sv' is used
// The iterator form assigns each element too.
#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::vector<std::string> v{std::string(40, 'a')};
  std::string_view sv = v[0];
  std::transform(v.begin(), v.end(), v.begin(), [](const std::string& s) {
    return s + std::string(40, 'b');
  });
  return sv[3];
}
