// why: `%s` reads until it finds a 0. A plain `char *` points to one character, with no promise of a 0 after it. A `const char *` is a string.
#include <stdio.h>
void f(const char *p) {
  printf("%s\n", p);
}
