// expect: an argument that overlaps a mutable reference argument
#include <span>
#include <vector>
int f(const std::span<std::vector<int>> &s, const int &x) {
  s[0].clear();
  s[0].shrink_to_fit();
  return x;
}
int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  std::span<std::vector<int>> sp(vv);
  return f(sp, vv[0][0]);
}
