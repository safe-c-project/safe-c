// expect: a call through a function pointer that passes or returns a borrow
#include <vector>
int f(std::vector<int> &v, const int &x) {
  v.clear();
  v.shrink_to_fit();
  return x;
}
int main() {
  std::vector<int> v{1, 2, 3};
  auto fp = f;
  return fp(v, v[0]);
}
