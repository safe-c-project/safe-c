// expect: a static that holds a pointer or reference to something other than a static const table, a string literal or null
// A static const pointer initialized at run time, not from a literal: it keeps
// the buffer of the first call's string, which is gone by the second call.
#include <string>
std::string name(int n) {
  std::string t(40, (char)('a' + n));
  static const char* const kFirst = t.c_str();
  return std::string(kFirst);
}
int main() {
  name(0);
  return (int)name(1).size();
}
