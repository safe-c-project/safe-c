// expect: 'w' points into 's', which a later call may move or free before 'w' is used
#include <algorithm>
#include <string>
#include <string_view>
#include <utility>
int main() {
  std::string s(100, 'a');
  std::string_view sv(s);
  std::string_view w = std::max(sv, std::string_view());
  s.assign(1000, 'b');
  return w.size() > 50 ? w[50] : 0;
}
