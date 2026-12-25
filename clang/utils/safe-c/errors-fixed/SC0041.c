// why: If `s` contains `%s` or `%n`, `printf` reads or writes memory that you never passed. Print it as data.
#include <stdio.h>
void f(const char *s) {
  printf("%s", s);
}
