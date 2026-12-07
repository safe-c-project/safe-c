// expect: 'w' points into 's', which a later call may move or free before 'w' is used
#include <string>
#include <string_view>
int main() {
  std::string s(100, 'a');
  std::string_view sv = s;
  std::string_view w = sv.substr(10);
  s = std::string(1000, 'b');
  return w[50];
}
