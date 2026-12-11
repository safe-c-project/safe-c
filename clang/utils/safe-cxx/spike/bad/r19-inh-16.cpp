// expect: 's' points into 'b', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
class Buf {
  std::vector<int> v_ = std::vector<int>(3, 7);
 public:
  auto begin() { return v_.begin(); }
  auto end() { return v_.end(); }
  void grow() { v_.assign(100, 1); }
};
int main() {
  Buf b;
  std::span<int> s(b);
  b.grow();
  std::printf("%d\n", s[0]);
}
