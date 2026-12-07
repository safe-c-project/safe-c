// expect: std::valarray
#include <valarray>
int main() {
  std::valarray<int> va(4);
  std::valarray<int> w = va[std::slice(2, 100, 3)];
  return w[50];
}
