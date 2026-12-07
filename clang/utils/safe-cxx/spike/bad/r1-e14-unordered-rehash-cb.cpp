// expect: an argument that overlaps a mutable reference argument
#include <algorithm>
#include <unordered_map>
int main() {
  std::unordered_map<int, int> m{{1, 1}, {2, 2}};
  std::unordered_map<int, int> &a = m;
  int s = 0;
  std::for_each(m.begin(), m.end(), [&](auto &kv) {
    a.clear();
    s += kv.second;
  });
  return s;
}
