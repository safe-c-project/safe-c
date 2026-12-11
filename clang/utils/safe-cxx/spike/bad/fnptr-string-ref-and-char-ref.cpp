// expect: a call through a function pointer that passes or returns a borrow
// A reference to a class is still refused: the callee can change it while a scalar reference points into it.
#include <string>
static char f(std::string &s, char &c) { s.clear(); s.shrink_to_fit(); return c; }
int main() {
  std::string s(100, 'x');
  char (*g)(std::string &, char &) = f;
  return g(s, s[50]);
}
