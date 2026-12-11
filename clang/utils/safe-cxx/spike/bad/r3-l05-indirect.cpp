// expect: std::valarray
#include <cstddef>
#include <valarray>
int main() {
  std::valarray<int> va(4);
  std::valarray<std::size_t> idx(1);
  idx[0] = 1000;
  va[idx] = 5;
  return va[0];
}
