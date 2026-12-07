// expect: the range-for loop's iterator points into 'v', which a later call may move or fr
#include <span>
#include <vector>
int main() {
  std::vector<int> v(10, 1);
  std::span<int> sp(v);
  int n = 0;
  for (int x : sp.subspan(1)) {
    n += x;
    if (n < 3)
      v.assign(1000, 2);
  }
  return n;
}
