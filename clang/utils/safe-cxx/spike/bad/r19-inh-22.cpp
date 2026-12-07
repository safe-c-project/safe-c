// expect: 's' points into 'm', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {};
int main() {
  MyVec m;
  m.assign(3, 7);
  std::span<int> s = std::span(m).subspan(1);
  m.assign(100, 1);
  std::printf("%d\n", s[0]);
}
