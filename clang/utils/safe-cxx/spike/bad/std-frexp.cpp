// frexp writes through a raw int* (issue #140).
// expect: 'frexp' is not allowed
#include <cmath>
double f(double x) {
  int e = 0;
  return std::frexp(x, &e) + e;
}
