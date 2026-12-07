// expect: 'w' points into 's', which a later call may move or free before 'w' is used
#include <string>
#include <string_view>
int main() {
  std::string s(100, 'x');
  std::string_view sv(s.c_str());
  std::string_view w = sv.substr(0);
  s.assign(1000, 'y');
  return w[50];
}
