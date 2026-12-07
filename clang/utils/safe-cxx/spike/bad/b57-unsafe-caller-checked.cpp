// expect: an __unsafe function that returns a reference, pointer or view without saying what it borrows from
#include <string>
#include <string_view>
#include <vector>
__unsafe const char &first(const std::string &s) { return s[0]; }
char f() {
  std::string s = "ab";
  const char &c = first(s);
  s.assign(100, 'y');
  return c;
}
