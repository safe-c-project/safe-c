// expect: 'view' points into 'g', which a later call may move or free before 'view' is use
#include <vector>
#include <span>
#include <cstdio>
class Grid {
  std::vector<int> cells_ = std::vector<int>(4, 1);
 public:
  auto begin() { return cells_.begin(); }
  auto end() { return cells_.end(); }
  void resize(size_t n) { cells_.resize(n); }
};
int sum(std::span<const int> s) { int t = 0; for (int x : s) t += x; return t; }
int main() {
  Grid g;
  std::span<const int> view(g);
  g.resize(1000);
  std::printf("%d\n", sum(view));
}
