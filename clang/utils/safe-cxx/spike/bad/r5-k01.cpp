// expect: an argument that overlaps a mutable reference argument
#include <vector>
int main() {
  std::vector<int> v(10, 1);
  auto it = v.begin();
  auto k = it + 0;
  v.assign(1000, *k);
  return v[999];
}
