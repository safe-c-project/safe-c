// why: `__bounds_proven` promises that no check is needed when the program runs, so the function itself has to show that `i` is less than `n`.
#include <stddef.h>
__bounds_proven static int
at(const int *__counted_by(n) a, size_t n,
   size_t i) {
  if (i < n) return a[i];
  return 0;
}
int f(void) {
  int a[3] = {1, 2, 3};
  return at(a, 3, 2);
}
