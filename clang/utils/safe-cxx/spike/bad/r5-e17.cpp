// expect: 'w' points into 's', which a later call may move or free before 'w' is used
#include <string>
#include <string_view>
int main() {
  std::string s(100, 'a');
  std::string_view sv = s;
  std::string_view w = sv;
  w = w.substr(1);
  s.clear();
  s.shrink_to_fit();
  return w[50];
}
