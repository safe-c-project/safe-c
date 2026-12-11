// expect: std::getenv other than as an if condition variable used only in the first branch
// The condition variable is null in the else branch.
#include <cstdlib>
#include <string>
int main() {
  std::string s;
  if (const char *h = std::getenv("SAFECXX_UNSET"))
    s = "set";
  else
    s = h;
  return (int)s.size();
}
