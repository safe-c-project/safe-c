// expect: a call through a function pointer that passes or returns a borrow
#include <vector>
int &first(std::vector<int> &v) { return v[0]; }
int main() {
  std::vector<int> v{1, 2, 3};
  int &(*fp)(std::vector<int> &) = first;
  int &r = fp(v);
  v.clear();
  v.shrink_to_fit();
  r = 1;
  return 0;
}
