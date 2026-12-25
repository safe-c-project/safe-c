// expect: parameter in intra-TU function should be annotated [[clang::lifetimebound]]
#include <vector>
int &pick(int &a [[clang::lifetimebound]], int &b) { return b; }
int &g(int &a) {
  int b = 2;
  return pick(a, b);
}
