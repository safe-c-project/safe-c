// expect: std::reference_wrapper
#include <functional>
#include <vector>
int f(std::reference_wrapper<std::vector<int>> w, const int &x) {
  w.get().clear();
  w.get().shrink_to_fit();
  return x;
}
int main() {
  std::vector<int> v{1, 2, 3};
  return f(std::ref(v), v[0]);
}
