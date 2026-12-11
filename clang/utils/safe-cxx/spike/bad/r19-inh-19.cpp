// expect: 's' points into 'm', which a later call may move or free before 's' is used
#include <vector>
#include <span>
#include <cstdio>
template <class T> struct MyVec : std::vector<T> {};
int main() {
  MyVec<int> m;
  m.assign(3, 7);
  std::span<const int> s(m);
  std::vector<int>& base = m;
  base.assign(100, 1);
  std::printf("%d\n", s[0]);
}
