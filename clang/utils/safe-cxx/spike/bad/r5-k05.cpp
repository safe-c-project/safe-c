// expect: an argument that overlaps a mutable reference argument
#include <span>
#include <vector>
void f(std::vector<int> &v, const int &x) {
  v.assign(1000, 0);
  v[0] = x;
}
int main() {
  std::vector<int> v(10, 1);
  std::span<int> sp(v);
  f(v, sp[3]);
  return v[0];
}
