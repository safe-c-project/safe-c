#include <stdio.h>
union _Tagged_by(other) uu { double d _When(0); long n _When(1); };
struct sh { int kind; int other; union uu u; };
long area(const struct sh *s);
int main(void) {
  struct sh s = {.kind = 1, .other = 0, .u = {.d = 1.0}};
  printf("%ld\n", area(&s));
  return 0;
}
