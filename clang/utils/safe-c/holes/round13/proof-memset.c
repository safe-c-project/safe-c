// expect: SC0031
#include <string.h>
#include <stdio.h>
struct S { int i; };
__bounds_proven static int f(struct S *s) {
  int a[10] = {0};
  if (s->i + (memset(s, 1, sizeof *s), 0) < 10 && s->i >= 0)
    return a[s->i];
  return -1;
}
int main(void) { struct S s = {0}; printf("%d\n", f(&s)); return 0; }
