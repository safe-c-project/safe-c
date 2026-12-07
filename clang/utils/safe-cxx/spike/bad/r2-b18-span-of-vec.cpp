// expect: an argument that overlaps a mutable reference argument
#include <span>
#include <vector>
int f(std::span<std::vector<int>> s, const int &x) {
  s[0].clear();
  s[0].shrink_to_fit();
  return x;
}
int main() {
  std::vector<std::vector<int>> vv{{1, 2, 3}};
  return f(vv, vv[0][0]);
}
