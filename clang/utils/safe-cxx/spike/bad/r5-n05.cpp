// expect: the range-for loop's iterator points into 's', which a later call may move or fr
#include <string>
#include <string_view>
#include <vector>
int main() {
  std::string s(100, 'a');
  std::string_view sv(s);
  int n = 0;
  for (char c : sv.substr(1)) {
    n += c;
    s.assign(1000, 'b');
  }
  return n & 1;
}
