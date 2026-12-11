// expect: an argument that overlaps a mutable reference argument
#include <span>
#include <vector>
int main() {
  std::vector<int> v(10, 1);
  std::span<int> sp(v);
  v.assign(1000, sp[0]);
  return v[999];
}
