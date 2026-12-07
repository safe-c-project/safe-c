// expect: 's' points into 'm', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {};
int peek(MyVec& m) {
  std::span<int> s(m);
  m.push_back(1);
  m.assign(100, 1);
  return s[0];
}
int main() {
  MyVec m;
  m.assign(3, 7);
  std::printf("%d\n", peek(m));
}
