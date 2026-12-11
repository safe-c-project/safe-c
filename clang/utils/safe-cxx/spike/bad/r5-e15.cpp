// expect: 'it' points into 'v', which a later call may move or free before 'it' is used
#include <vector>
int main() {
  std::vector<int> v(100, 1);
  auto it = v.begin();
  it = it + 10;
  v.assign(1000, 2);
  return *it;
}
