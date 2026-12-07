// expect: 'w' points into 's', which a later call may move or free before 'w' is used
#include <iterator>
#include <string>
#include <string_view>
int main() {
  std::string s(100, 'a');
  std::string_view sv(s);
  std::string_view w = sv;
  w = sv.substr(2);
  s.assign(1000, 'b');
  return w[3];
}
