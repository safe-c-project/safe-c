// A range-for over a standard container never leaves it, so it is allowed in a __bounds_proven function.
#include <deque>
#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>
struct Row {
  std::vector<int> cells;
};
__bounds_proven int sum(const std::vector<int> &v) {
  int s = 0;
  for (int x : v)
    s += x;
  return s;
}
__bounds_proven int others(const std::deque<int> &d, const std::list<int> &l, const std::set<int> &t,
                           const std::map<int, int> &m, const Row &r) {
  int s = 0;
  for (int x : d)
    s += x;
  for (int x : l)
    s += x;
  for (int x : t)
    s += x;
  for (const auto &[k, x] : m)
    s += k + x;
  for (int x : r.cells)
    s += x;
  return s;
}
// m[k] adds a missing key, so it has no bounds to prove.
__bounds_proven void fill(std::vector<int> &v, std::map<int, int> &m) {
  for (int &x : v)
    x = 1;
  m[2] = 3;
}
int main() {
  std::vector<int> v(4);
  std::map<int, int> m;
  fill(v, m);
  Row r{v};
  return sum(v) + others({1}, {2}, {3}, m, r) == 4 + 1 + 2 + 3 + 5 + 4 ? 0 : 1;
}
