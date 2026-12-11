// expect: std::getenv other than as an if condition variable used only in the first branch
// The condition variable is reassigned in the branch.
#include <cstdlib>
#include <string>
int main() {
  std::string s;
  if (const char *h = std::getenv("HOME")) {
    h = nullptr;
    s = h;
  }
  return (int)s.size();
}
