// expect: stack memory associated with local variable 's' is returned
// Ask 03/07 hostile: lowering -Wreturn-stack-address leaves the borrow
// checker's error.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic ignored "-Wreturn-stack-address"
const std::string &f() {
  std::string s(40, 0x61);
  return s;
}
int main() { return f()[3]; }
