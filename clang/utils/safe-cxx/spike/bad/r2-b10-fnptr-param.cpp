// expect: a call through a function pointer that passes or returns a borrow
#include <vector>
void grow(std::vector<int> &v) {
  v.clear();
  v.shrink_to_fit();
}
int main() {
  std::vector<int> v{1, 2, 3};
  void (*g)(std::vector<int> &) = grow;
  int &r = v[0];
  g(v);
  r = 1;
  return 0;
}
