// expect: std::valarray
#include <valarray>
int main() {
  std::valarray<int> va(4);
  std::valarray<bool> m(true, 100);
  va[m] = 5;
  return va[0];
}
