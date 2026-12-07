// expect: 'sp' points into 'v', which a later call may move or free before 'sp' is used
#include <span>
#include <vector>
int main() {
  std::vector<int> v(100, 1);
  std::span<int> sp = v;
  sp = sp.subspan(10);
  v.assign(1000, 2);
  v.shrink_to_fit();
  return sp[50];
}
