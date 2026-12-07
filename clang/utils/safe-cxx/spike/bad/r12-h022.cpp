// expect: a printf format that is not a literal
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
int main() {
  std::string s = "%s%s%s%s%s%s%s%s";
  std::printf(s.c_str(), "a");
  return 0;
}
