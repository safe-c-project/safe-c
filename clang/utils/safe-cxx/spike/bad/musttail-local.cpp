// expect: stack memory associated with local variable 't' is returned
#include <string>
struct S { int n = 0; };
static int len(const S &s) { return s.n; }
static int go(const S &s) {
  S t = s;
  [[clang::musttail]] return len(t);
}
int main() { S s; return go(s); }
