// expect: 'r' points into 'v', which a later call may move or free before 'r' is used
#include <span>
#include <vector>
int main() {
  std::vector<int> v(100, 1);
  std::span<int> sp(v);
  int &r = sp[3];
  v.assign(1000, 2);
  return r;
}
