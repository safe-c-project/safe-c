// expect: stack memory associated with local variable 'x' is returned
// Ask 03/07 hostile: lowering -Wdangling leaves the borrow checker's error.
#include <span>
#include <string>
#include <string_view>
#include <vector>
#pragma clang diagnostic ignored "-Wdangling"
int &f() {
  int x = 1;
  int &r = x;
  return r;
}
int main() { return f(); }
