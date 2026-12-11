// expect: 's' points into 'm', which a later call may move or free before 's' is used
// moved
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {};
int main() {
  MyVec m;
  m.assign(3, 7);
  std::span<int> s(m);
  std::vector<int> w = std::move(m);
  w.assign(100, 1);
  std::printf("%d\n", s[0]);
}
