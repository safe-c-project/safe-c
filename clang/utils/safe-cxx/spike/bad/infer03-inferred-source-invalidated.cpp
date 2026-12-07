// expect: 'r' points into 'm', which a later call may move or free before 'r' is used
// Same, simpler: the map dies at the end of its block.
#include <map>
static const int &f4(std::map<int, int> &map, const int &key) { return map[key]; }
int main() {
  int k = 1;
  int out = 0;
  {
    std::map<int, int> m;
    const int &r = f4(m, k);
    m.clear();
    out = r;
  }
  return out;
}
