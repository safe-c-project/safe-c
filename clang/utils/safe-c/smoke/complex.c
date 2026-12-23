// Needs compiler-rt's builtins (__divdc3), which the macOS package once lacked.
#include <complex.h>
#include <stdio.h>
int main(int argc, char **argv) {
  double _Complex a = argc + 2.0 * I, b = 3.0 + argc * I;
  printf("%.1f\n", creal(a / b));
  return 0;
}
