// expect: a function taking writable references handed to a library function
#include <algorithm>
#include <cstdio>
#include <functional>
#include <vector>
struct S {
  std::vector<int> v = {1, 2, 3};
};
int &key(S &s) {
  s.v.clear();
  s.v.shrink_to_fit();
  s.v = {1, 2, 3};
  return s.v[0];
}
int main() {
  std::vector<S> v(9);
  std::ranges::nth_element(v.begin(), v.begin() + 4, v.end(),
                           std::ranges::less{}, key);
  printf("%d\n", v[0].v[0]);
}
