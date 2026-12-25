// expect: parameter in intra-TU function should be annotated [[clang::lifetimebound]]
// A recursive call is checked with the elided contract, so the body cannot
// widen its own contract.
#include <map>
static const int &f(std::map<int, int> &map, const int &key, int n) {
  return n ? f(map, key, n - 1) : map[key];
}
int main() {
  std::map<int, int> m;
  const int &r = f(m, 200, 2);
  return r;
}
