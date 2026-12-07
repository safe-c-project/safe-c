// expect: std::valarray
#include <valarray>
int main() {
  std::valarray<int> va(4);
  va[std::slice(0, 100, 1)] = 5;
  return va[0];
}
