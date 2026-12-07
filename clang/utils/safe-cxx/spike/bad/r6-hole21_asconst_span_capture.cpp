// expect: capturing a view or iterator that can write
#include <algorithm>
#include <span>
#include <utility>
#include <vector>
int main() {
  std::vector<std::vector<int>> vv(2, std::vector<int>(4, 1));
  std::span<std::vector<int>> sp(vv);
  std::vector<int> idx{0};
  int &r = vv[0][0];
  std::for_each(idx.begin(), idx.end(), [&s = std::as_const(sp)](int i) {
    s[i].clear();
    s[i].shrink_to_fit();
  });
  return r;
}
