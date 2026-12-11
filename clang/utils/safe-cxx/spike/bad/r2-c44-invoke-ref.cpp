// expect: 'invoke' is not allowed in Safe C++; it is not on the Safe C++ library list
#include <functional>
#include <vector>
int f(std::vector<int> &v, const int &x) {
  v.clear();
  v.shrink_to_fit();
  return x;
}
int main() {
  std::vector<int> v{1, 2, 3};
  return std::invoke(f, std::ref(v), std::cref(v[0]));
}
