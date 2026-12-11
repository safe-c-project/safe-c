// expect: 's' points into 'vv', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {};
int main() {
  std::vector<MyVec> vv(1);
  vv[0].assign(3, 7);
  std::span<int> s(vv[0]);
  vv[0].assign(100, 1);
  std::printf("%d\n", s[0]);
}
