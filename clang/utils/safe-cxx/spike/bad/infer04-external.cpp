// expect: parameter in intra-TU function should be annotated [[clang::lifetimebound]]
// An external function's contract must not depend on its body: other files
// call it with the elided contract (the key), so it needs an annotation.
#include <map>
const int &f4(std::map<int, int> &map, const int &key) { return map[key]; }
int main() {
  std::map<int, int> m;
  return f4(m, 1);
}
