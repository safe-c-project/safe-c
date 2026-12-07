// expect: 's' points into 'b', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {};
struct Box { MyVec m; };
int main() {
  Box b;
  b.m.assign(3, 7);
  std::span<int> s(b.m);
  b.m.assign(100, 1);
  std::printf("%d\n", s[0]);
}
