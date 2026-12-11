// expect: 's' points into 'm', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
struct MyVec : std::vector<int> {
  using std::vector<int>::vector;
};
int main() {
  MyVec m(3, 7);
  std::span<int> s(m);
  m.assign(100, 1);
  std::printf("%d\n", s[0]);
}
