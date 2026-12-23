#define TU union _Tagged_by(other)
#include "h.h"
#include <stdio.h>
int main(void) {
  struct sh s = {.kind = 1, .other = 0, .u = {.d = 1.0}};
  printf("%ld\n", area(&s));
  return 0;
}
