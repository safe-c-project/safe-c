// expect: temporary object does not live long enough
// Declared before use, defined after: callers used the elided contract, so no widening.
#include <map>
static const int &f4(std::map<int, int> &map, const int &key);
int main() {
  std::map<int, int> m;
  const int &r = f4(m, 200);
  return r;
}
static const int &f4(std::map<int, int> &map, const int &key) { return map[key]; }
