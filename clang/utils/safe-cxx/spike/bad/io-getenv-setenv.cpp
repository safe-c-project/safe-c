// expect: std::getenv other than as an if condition variable used only in the first branch
// The getenv result is kept as a raw pointer while setenv replaces it.
#include <cstdlib>
#include <string>
int main() {
  const char *h = std::getenv("HOME");
  setenv("HOME", "/tmp", 1);
  std::string s = h;
  return (int)s.size();
}
