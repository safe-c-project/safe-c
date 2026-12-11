// expect: 'sp' points into 's', which a later call may move or free before 'sp' is used
#include <string>
#include <span>
#include <cstdio>
struct MyStr : std::string {};
int main() {
  MyStr s;
  s.assign(100, 'a');
  std::span<char> sp(s);
  s.append(1000, 'b');
  std::printf("%c\n", sp[0]);
}
