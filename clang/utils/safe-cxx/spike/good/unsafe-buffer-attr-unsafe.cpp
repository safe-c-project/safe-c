// Calling a [[clang::unsafe_buffer_usage]] function from an __unsafe wrapper,
// which is what the attribute asks for, and using the safe overload directly.
#include <span>
#include <vector>

[[clang::unsafe_buffer_usage]] __unsafe int sum_ptr(const int *p, int n) {
  int t = 0;
  for (int i = 0; i < n; i++)
    t += p[i];
  return t;
}
__unsafe int sum_all(const std::vector<int> &v) {
  return sum_ptr(v.data(), (int)v.size());
}

int main() {
  std::vector<int> v{1, 2, 3};
  return sum_all(v) == 6 ? 0 : 1;
}
