// expect: a raw pointer handed to std::span
// A span from an array and a count: the count is not checked against the array.
#include <cstddef>
#include <span>
template <std::size_t N> int last(const int (&a)[N]) {
  std::span<const int> s(a, N + 4);
  return s[N + 3];
}
int main() {
  static constexpr int kA[2] = {1, 2};
  return last(kA);
}
