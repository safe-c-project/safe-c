// expect: a temporary of a class that holds a borrow
#include <vector>
void f(std::vector<bool> &v, std::vector<bool>::reference r) {
  v.clear();
  v.shrink_to_fit();
  r = true;
}
int main() {
  std::vector<bool> v(200, false);
  f(v, v[0]);
  return 0;
}
