// expect: 's' points into 'm', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {};
int main() {
  MyVec m;
  m.assign(3, 7);
  std::span<int> s(m);
  MyVec other;
  m = other;
  m.shrink_to_fit();
  std::printf("%d\n", s[0]);
}
