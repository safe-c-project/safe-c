// expect: 'c' points into 's', which a later call may move or free before 'c' is used
#include <string>
#include <string_view>
int main() {
  std::string s(100, 'a');
  std::string_view sv(s);
  const char &c = sv[3];
  s.assign(1000, 'b');
  return c;
}
